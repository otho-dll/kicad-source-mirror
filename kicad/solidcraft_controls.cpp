/*
 * This program source code file is part of KiCad, a free EDA CAD application.
 *
 * Copyright The KiCad Developers, see AUTHORS.txt for contributors.
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "solidcraft_controls.h"
#include "solidcraft_widgets.h"

#include <eda_draw_frame.h>
#include <id.h>
#include <kiway_player.h>
#include <widgets/msgpanel.h>

#include <wx/bmpcbox.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/combobox.h>
#include <wx/dcclient.h>
#include <wx/dcbuffer.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/statusbr.h>


static const int SYNC_PERIOD_MS = 200;


static bool isViewControl( int aId )
{
    return aId == ID_ON_GRID_SELECT || aId == ID_ON_ZOOM_SELECT;
}


/// Controls that can be mirrored (wxComboBox derives from wxChoice on MSW: test it first).
static bool isSupported( wxWindow* aWindow )
{
    return dynamic_cast<wxComboBox*>( aWindow ) || dynamic_cast<wxChoice*>( aWindow )
           || dynamic_cast<wxCheckBox*>( aWindow );
}


wxWindow* SolidCraftFindToolbarControl( KIWAY_PLAYER* aPlayer, int aId )
{
    if( !aPlayer )
        return nullptr;

    for( wxWindow* control : aPlayer->GetToolbarControls() )
    {
        if( control->GetId() == aId )
            return control;
    }

    return nullptr;
}


void SolidCraftUpdateControl( wxWindow* aControl )
{
    // The editor updates its (hidden) toolbar controls from its UI update handlers; the event
    // goes up to the editor frame (through the shell's event routing).
    wxUpdateUIEvent update( aControl->GetId() );
    update.SetEventObject( aControl );
    aControl->HandleWindowEvent( update );
}


void SolidCraftSelectControlItem( wxWindow* aControl, int aSelection )
{
    wxEventType type = wxEVT_NULL;

    if( wxCheckBox* check = dynamic_cast<wxCheckBox*>( aControl ) )
    {
        check->SetValue( aSelection != 0 );
        type = wxEVT_CHECKBOX;
    }
    else if( wxComboBox* combo = dynamic_cast<wxComboBox*>( aControl ) )
    {
        combo->SetSelection( aSelection );
        type = wxEVT_COMBOBOX;
    }
    else if( wxChoice* choice = dynamic_cast<wxChoice*>( aControl ) )
    {
        choice->SetSelection( aSelection );
        type = wxEVT_CHOICE;
    }

    if( type == wxEVT_NULL )
        return;

    // The event the control sends when the user changes it; it goes up to the editor frame
    wxCommandEvent event( type, aControl->GetId() );
    event.SetEventObject( aControl );
    event.SetInt( aSelection );

    if( wxItemContainerImmutable* items = dynamic_cast<wxItemContainerImmutable*>( aControl ) )
    {
        if( aSelection >= 0 && aSelection < (int) items->GetCount() )
            event.SetString( items->GetString( aSelection ) );
    }

    aControl->HandleWindowEvent( event );
}


static wxArrayString itemStrings( wxItemContainerImmutable* aContainer )
{
    wxArrayString strings;

    for( unsigned ii = 0; ii < aContainer->GetCount(); ++ii )
        strings.Add( aContainer->GetString( ii ) );

    return strings;
}


CONTROL_MIRROR_PANEL::CONTROL_MIRROR_PANEL( wxWindow* aParent, int aRows,
                                            const wxString& aTitle ) :
        wxPanel( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
        m_player( nullptr ),
        m_rows( std::max( aRows, 1 ) ),
        m_grid( nullptr ),
        m_title( nullptr ),
        m_timer( this ),
        m_syncing( false )
{
    wxBoxSizer* sizer = new wxBoxSizer( wxVERTICAL );

    m_grid = new wxFlexGridSizer( m_rows, 1, FromDIP( 3 ), FromDIP( 6 ) );
    m_grid->SetFlexibleDirection( wxHORIZONTAL );

    if( aTitle.IsEmpty() )
    {
        sizer->Add( m_grid, 1, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, FromDIP( 4 ) );
    }
    else
    {
        // A ribbon group: separator on the left, the group name below
        sizer->AddStretchSpacer();
        sizer->Add( m_grid, 0, wxLEFT | wxRIGHT, FromDIP( 10 ) );
        sizer->AddStretchSpacer();

        m_title = new wxStaticText( this, wxID_ANY, aTitle );
        m_title->SetForegroundColour( SolidCraftMix( GetBackgroundColour(),
                                                     GetForegroundColour(), 0.75 ) );
        sizer->Add( m_title, 0, wxALIGN_CENTER_HORIZONTAL | wxBOTTOM, FromDIP( 3 ) );

        Bind( wxEVT_PAINT, &CONTROL_MIRROR_PANEL::onPaint, this );
    }

    SetSizer( sizer );

    Bind( wxEVT_CHOICE, &CONTROL_MIRROR_PANEL::onCopyEvent, this );
    Bind( wxEVT_COMBOBOX, &CONTROL_MIRROR_PANEL::onCopyEvent, this );
    Bind( wxEVT_CHECKBOX, &CONTROL_MIRROR_PANEL::onCopyEvent, this );
    Bind( wxEVT_TIMER, [this]( wxTimerEvent& ) { sync(); } );
}


CONTROL_MIRROR_PANEL::~CONTROL_MIRROR_PANEL()
{
    m_timer.Stop();
}


void CONTROL_MIRROR_PANEL::SetPlayer( KIWAY_PLAYER* aPlayer )
{
    m_player = aPlayer;

    rebuild();

    if( m_player )
        m_timer.Start( SYNC_PERIOD_MS );
    else
        m_timer.Stop();
}


std::vector<wxWindow*> CONTROL_MIRROR_PANEL::sources() const
{
    std::vector<wxWindow*> result;

    if( !m_player )
        return result;

    for( wxWindow* control : m_player->GetToolbarControls() )
    {
        if( !isSupported( control ) )
            continue;

        if( !isViewControl( control->GetId() ) )
            result.push_back( control );
    }

    return result;
}


wxWindow* CONTROL_MIRROR_PANEL::findSource( int aId ) const
{
    for( wxWindow* control : sources() )
    {
        if( control->GetId() == aId )
            return control;
    }

    return nullptr;
}


void CONTROL_MIRROR_PANEL::rebuild()
{
    Freeze();

    m_grid->Clear( true );
    m_mirrors.clear();

    std::vector<wxWindow*> controls = sources();

    for( wxWindow* src : controls )
    {
        wxWindow* copy = nullptr;

        if( wxBitmapComboBox* combo = dynamic_cast<wxBitmapComboBox*>( src ) )
        {
            copy = new wxBitmapComboBox( this, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                         wxDefaultSize, 0, nullptr, wxCB_READONLY );
        }
        else if( dynamic_cast<wxComboBox*>( src ) )
        {
            copy = new wxComboBox( this, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                   wxDefaultSize, 0, nullptr, wxCB_READONLY );
        }
        else if( dynamic_cast<wxChoice*>( src ) )
        {
            copy = new wxChoice( this, wxID_ANY );
        }
        else if( wxCheckBox* check = dynamic_cast<wxCheckBox*>( src ) )
        {
            copy = new wxCheckBox( this, wxID_ANY, check->GetLabel() );
        }

        if( !copy )
            continue;

        copy->SetToolTip( src->GetToolTipText() );
        m_mirrors.push_back( { src->GetId(), copy } );
    }

    // Column by column: the first rows of a column are filled first
    int count = (int) m_mirrors.size();
    int rows = std::min( m_rows, std::max( count, 1 ) );
    int cols = ( count + rows - 1 ) / rows;

    m_grid->SetRows( rows );
    m_grid->SetCols( std::max( cols, 1 ) );

    for( int row = 0; row < rows; ++row )
    {
        for( int col = 0; col < cols; ++col )
        {
            int idx = col * rows + row;

            if( idx < count )
                m_grid->Add( m_mirrors[idx].copy, 0, wxALIGN_CENTER_VERTICAL | wxEXPAND );
            else
                m_grid->AddSpacer( 0 );
        }
    }

    sync();

    Show( !m_mirrors.empty() );
    Thaw();

    InvalidateBestSize();

    if( GetParent() )
        GetParent()->Layout();
}


void CONTROL_MIRROR_PANEL::sync()
{
    if( m_syncing || !m_player )
        return;

    // Toolbar controls created or destroyed by the editor
    std::vector<wxWindow*> controls = sources();
    bool                   changed = controls.size() != m_mirrors.size();

    for( size_t ii = 0; !changed && ii < controls.size(); ++ii )
        changed = controls[ii]->GetId() != m_mirrors[ii].id;

    if( changed )
    {
        rebuild();
        return;
    }

    if( !IsShownOnScreen() )
        return;

    m_syncing = true;

    bool resized = false;

    for( size_t ii = 0; ii < controls.size(); ++ii )
    {
        wxWindow* src = controls[ii];
        wxWindow* copy = m_mirrors[ii].copy;

        SolidCraftUpdateControl( src );

        if( copy->IsThisEnabled() != src->IsThisEnabled() )
            copy->Enable( src->IsThisEnabled() );

        if( wxBitmapComboBox* srcCombo = dynamic_cast<wxBitmapComboBox*>( src ) )
        {
            wxBitmapComboBox* copyCombo = static_cast<wxBitmapComboBox*>( copy );

            if( itemStrings( srcCombo ) != itemStrings( copyCombo ) )
            {
                copyCombo->Clear();

                for( unsigned jj = 0; jj < srcCombo->GetCount(); ++jj )
                    copyCombo->Append( srcCombo->GetString( jj ), srcCombo->GetItemBitmap( jj ) );

                resized = true;
            }

            if( copyCombo->GetSelection() != srcCombo->GetSelection() )
                copyCombo->SetSelection( srcCombo->GetSelection() );
        }
        else if( wxItemContainer* srcItems = dynamic_cast<wxItemContainer*>( src ) )
        {
            // wxChoice, wxComboBox
            wxItemContainer* copyItems = dynamic_cast<wxItemContainer*>( copy );
            wxArrayString    strings = itemStrings( srcItems );

            if( copyItems && strings != itemStrings( copyItems ) )
            {
                copyItems->Set( strings );
                resized = true;
            }

            if( copyItems && copyItems->GetSelection() != srcItems->GetSelection() )
                copyItems->SetSelection( srcItems->GetSelection() );
        }
        else if( wxCheckBox* srcCheck = dynamic_cast<wxCheckBox*>( src ) )
        {
            wxCheckBox* copyCheck = static_cast<wxCheckBox*>( copy );

            if( copyCheck->GetValue() != srcCheck->GetValue() )
                copyCheck->SetValue( srcCheck->GetValue() );
        }

        // Same width as the editor gives its control (e.g. the layer selector)
        int width = src->GetMinSize().x;

        if( width > 0 && copy->GetMinSize().x != width )
        {
            copy->SetMinSize( wxSize( width, -1 ) );
            resized = true;
        }
    }

    m_syncing = false;

    if( resized )
    {
        InvalidateBestSize();
        Layout();

        if( GetParent() )
            GetParent()->Layout();
    }
}


void CONTROL_MIRROR_PANEL::onCopyEvent( wxCommandEvent& aEvent )
{
    // Not skipped: the copies' events must not reach the shell frame
    if( m_syncing )
        return;

    const MIRROR* mirror = nullptr;

    for( const MIRROR& candidate : m_mirrors )
    {
        if( candidate.copy == aEvent.GetEventObject() )
            mirror = &candidate;
    }

    wxWindow* src = mirror ? findSource( mirror->id ) : nullptr;

    if( !src )
        return;

    SolidCraftSelectControlItem( src, aEvent.GetInt() );
}


void CONTROL_MIRROR_PANEL::onPaint( wxPaintEvent& aEvent )
{
    wxPaintDC dc( this );
    wxColour  separator = SolidCraftMix( GetBackgroundColour(), GetForegroundColour(), 0.25 );
    int       margin = FromDIP( 6 );

    dc.SetPen( wxPen( separator ) );
    dc.DrawLine( 0, margin, 0, GetClientSize().y - margin );
}


static const int STATUS_PERIOD_MS = 250;


STATUS_INFO::STATUS_INFO( wxWindow* aParent, EDA_DRAW_FRAME* aFrame ) :
        wxPanel( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
        m_frame( aFrame ),
        m_timer( this )
{
    SetBackgroundStyle( wxBG_STYLE_PAINT );

    Bind( wxEVT_PAINT, &STATUS_INFO::onPaint, this );
    Bind( wxEVT_TIMER, [this]( wxTimerEvent& ) { update(); } );

    m_timer.Start( STATUS_PERIOD_MS );
    update();
}


STATUS_INFO::~STATUS_INFO()
{
    m_timer.Stop();
}


void STATUS_INFO::update()
{
    if( !m_frame || !IsShownOnScreen() )
        return;

    std::vector<ENTRY> entries;

    // The main status text (its field of the status bar is hidden)
    if( wxStatusBar* statusBar = m_frame->GetStatusBar() )
    {
        wxString text = statusBar->GetStatusText( 0 );
        text.Trim().Trim( false );

        if( !text.IsEmpty() )
            entries.push_back( { wxEmptyString, text } );
    }

    if( EDA_MSG_PANEL* msgPanel = m_frame->GetMessagePanel() )
    {
        for( const MSG_PANEL_ITEM& item : msgPanel->GetItems() )
        {
            wxString name = item.GetUpperText();
            wxString value = item.GetLowerText();

            name.Trim().Trim( false );
            value.Trim().Trim( false );

            if( !name.IsEmpty() || !value.IsEmpty() )
                entries.push_back( { name, value } );
        }
    }

    bool changed = entries.size() != m_entries.size();

    for( size_t ii = 0; !changed && ii < entries.size(); ++ii )
    {
        changed = entries[ii].name != m_entries[ii].name
                  || entries[ii].value != m_entries[ii].value;
    }

    if( !changed )
        return;

    m_entries = std::move( entries );

    InvalidateBestSize();

    if( GetParent() )
        GetParent()->Layout();

    Refresh();
}


wxSize STATUS_INFO::DoGetBestSize() const
{
    int gap = FromDIP( 14 );
    int width = gap;

    for( const ENTRY& entry : m_entries )
    {
        if( !entry.name.IsEmpty() )
            width += GetTextExtent( entry.name ).x + FromDIP( 4 );

        width += GetTextExtent( entry.value ).x + gap;
    }

    // Leave room for the status bar fields
    int maxWidth = GetParent() ? GetParent()->GetClientSize().x * 3 / 5 : width;

    return wxSize( std::min( width, std::max( maxWidth, FromDIP( 100 ) ) ),
                   GetCharHeight() + FromDIP( 6 ) );
}


void STATUS_INFO::onPaint( wxPaintEvent& aEvent )
{
    wxAutoBufferedPaintDC dc( this );
    wxColour              bg = GetBackgroundColour();    // the shell gives the status bar's
    wxColour              fg = GetForegroundColour();
    wxColour              grey = SolidCraftMix( bg, fg, 0.6 );
    wxSize                size = GetClientSize();
    int                   gap = FromDIP( 14 );
    int                   x = gap;
    wxString              ellipsis = wxS( "\u2026" );

    dc.SetBackground( wxBrush( bg ) );
    dc.Clear();
    dc.SetFont( GetFont() );

    int y = ( size.y - GetCharHeight() ) / 2;

    for( const ENTRY& entry : m_entries )
    {
        int nameWidth = entry.name.IsEmpty() ? 0 : dc.GetTextExtent( entry.name ).x + FromDIP( 4 );
        int valueWidth = dc.GetTextExtent( entry.value ).x;

        if( x + nameWidth + valueWidth > size.x )
        {
            dc.SetTextForeground( grey );
            dc.DrawText( ellipsis, x, y );
            break;
        }

        if( !entry.name.IsEmpty() )
        {
            dc.SetTextForeground( grey );
            dc.DrawText( entry.name, x, y );
            x += nameWidth;
        }

        dc.SetTextForeground( fg );
        dc.DrawText( entry.value, x, y );
        x += valueWidth + gap;
    }
}
