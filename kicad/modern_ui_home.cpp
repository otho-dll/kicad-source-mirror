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

#include "modern_ui_home.h"
#include "modern_ui_widgets.h"
#include "modern_ui_dock_art.h"
#include "kicad_id.h"
#include "kicad_manager_frame.h"
#include "kicad_shell.h"
#include "widgets/filedlg_new_project.h"
#include <tools/kicad_manager_actions.h>

#include <bitmaps.h>
#include <build_version.h>
#include <confirm.h>
#include <file_history.h>
#include <hotkeys_basic.h>
#include <kiplatform/ui.h>
#include <paths.h>
#include <project.h>
#include <tool/actions.h>
#include <tool/tool_action.h>
#include <tool/tool_manager.h>
#include <wildcards_and_files_ext.h>

#include <algorithm>
#include <functional>

#include <wx/datetime.h>
#include <wx/dcbuffer.h>
#include <wx/dir.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/menu.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/translation.h>


static const int MAX_RECENT = 15;
static const int UPDATE_PERIOD_MS = 1000;


static void setFontScale( wxWindow* aWindow, double aScale, bool aBold )
{
    wxFont font = aWindow->GetFont();
    font.SetFractionalPointSize( font.GetFractionalPointSize() * aScale );

    if( aBold )
        font.MakeBold();

    aWindow->SetFont( font );
}


/// "just now", "5 min ago", "3 h ago", "4 Dec", "4 Dec 2024"
static wxString relativeDate( const wxDateTime& aDate )
{
    if( !aDate.IsValid() )
        return wxEmptyString;

    wxDateTime now = wxDateTime::Now();
    wxTimeSpan age = now - aDate;

    if( age.IsNegative() || age.GetMinutes() < 1 )
        return _( "just now" );

    if( age.GetHours() < 1 )
        return wxString::Format( _( "%d min ago" ), (int) age.GetMinutes() );

    if( age.GetHours() < 24 )
        return wxString::Format( _( "%d h ago" ), (int) age.GetHours() );

    if( aDate.GetYear() == now.GetYear() )
        return aDate.Format( wxS( "%d %b" ) );

    return aDate.Format( wxS( "%d %b %Y" ) );
}


/// @return the text of the hotkey of \a aAction (empty: none).
static wxString hotkeyText( const TOOL_ACTION& aAction )
{
    return aAction.GetHotKey() ? KeyNameFromKeyCode( aAction.GetHotKey() ) : wxString();
}


/**
 * Base of the hand-drawn items of the page: hover and pressed states, sends wxEVT_BUTTON when
 * clicked (if enabled).
 */
class HOME_ITEM : public wxControl
{
public:
    HOME_ITEM( wxWindow* aParent ) :
            wxControl( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
            m_hover( false ),
            m_pressed( false )
    {
        SetBackgroundStyle( wxBG_STYLE_PAINT );

        Bind( wxEVT_PAINT,
              [this]( wxPaintEvent& )
              {
                  wxAutoBufferedPaintDC dc( this );
                  dc.SetBackground( wxBrush( GetParent()->GetBackgroundColour() ) );
                  dc.Clear();
                  draw( dc );
              } );

        Bind( wxEVT_ENTER_WINDOW,
              [this]( wxMouseEvent& aEvent )
              {
                  m_hover = true;
                  Refresh();
                  aEvent.Skip();
              } );

        Bind( wxEVT_LEAVE_WINDOW,
              [this]( wxMouseEvent& aEvent )
              {
                  m_hover = false;
                  m_pressed = false;
                  Refresh();
                  aEvent.Skip();
              } );

        Bind( wxEVT_LEFT_DOWN,
              [this]( wxMouseEvent& )
              {
                  m_pressed = IsEnabled();
                  Refresh();
              } );

        Bind( wxEVT_LEFT_UP,
              [this]( wxMouseEvent& aEvent )
              {
                  bool click = m_pressed && GetClientRect().Contains( aEvent.GetPosition() );

                  m_pressed = false;
                  Refresh();

                  if( click )
                  {
                      wxCommandEvent event( wxEVT_BUTTON, GetId() );
                      event.SetEventObject( this );
                      ProcessWindowEvent( event );
                  }
              } );
    }

    bool AcceptsFocus() const override { return false; }

protected:
    virtual void draw( wxDC& aDC ) = 0;

    wxColour background() const { return GetParent()->GetBackgroundColour(); }
    wxColour grey() const { return ModernUiMix( background(), GetForegroundColour(), 0.55 ); }

    /// Fill of the item: \a aRatio of the text colour, more when hovered or pressed.
    wxColour fill( double aRatio ) const
    {
        double ratio = aRatio;

        if( IsEnabled() )
            ratio += m_pressed ? 0.10 : m_hover ? 0.05 : 0.0;

        return ModernUiMix( background(), GetForegroundColour(), ratio );
    }

    bool m_hover;
    bool m_pressed;
};


/// Entry of the side menu: label and hotkey; the selected one is highlighted.
class SIDE_ITEM : public HOME_ITEM
{
public:
    SIDE_ITEM( wxWindow* aParent, const wxString& aLabel, const wxString& aHotkey,
               bool aSelected = false ) :
            HOME_ITEM( aParent ),
            m_label( aLabel ),
            m_hotkey( aHotkey ),
            m_selected( aSelected )
    {
    }

protected:
    wxSize DoGetBestSize() const override
    {
        // Bold: the selected item
        wxFont bold = GetFont();
        bold.MakeBold();

        int labelWidth = 0;
        int labelHeight = 0;
        GetTextExtent( m_label, &labelWidth, &labelHeight, nullptr, nullptr, &bold );

        int width = 2 * FromDIP( 12 ) + labelWidth;

        if( !m_hotkey.IsEmpty() )
            width += FromDIP( 24 ) + GetTextExtent( m_hotkey ).x;

        return wxSize( width, FromDIP( 28 ) );
    }

    void draw( wxDC& aDC ) override
    {
        wxRect rect = GetClientRect();

        if( m_selected || ( m_hover && IsEnabled() ) )
            ModernUiDrawRoundedRect( aDC, rect, FromDIP( 6 ), fill( m_selected ? 0.10 : 0.0 ) );

        int pad = FromDIP( 12 );

        wxFont font = GetFont();

        if( m_selected )
            font.MakeBold();

        aDC.SetFont( font );
        aDC.SetTextForeground( IsEnabled() ? GetForegroundColour() : grey() );

        wxSize text = aDC.GetTextExtent( m_label );
        aDC.DrawText( m_label, pad, ( rect.height - text.y ) / 2 );

        if( !m_hotkey.IsEmpty() )
        {
            aDC.SetFont( GetFont() );
            aDC.SetTextForeground( grey() );
            wxSize key = aDC.GetTextExtent( m_hotkey );
            aDC.DrawText( m_hotkey, rect.width - pad - key.x, ( rect.height - key.y ) / 2 );
        }
    }

private:
    wxString m_label;
    wxString m_hotkey;
    bool     m_selected;
};


/// Large tile of the "New" row: icon, title, description; the primary one is accented.
class START_TILE : public HOME_ITEM
{
public:
    START_TILE( wxWindow* aParent, BITMAPS aIcon, const wxString& aTitle,
                const wxString& aDescription, bool aPrimary ) :
            HOME_ITEM( aParent ),
            m_icon( KiBitmapBundleDef( aIcon, 32 ) ),
            m_title( aTitle ),
            m_description( aDescription ),
            m_primary( aPrimary )
    {
    }

protected:
    wxSize DoGetBestSize() const override { return FromDIP( wxSize( 220, 76 ) ); }

    void draw( wxDC& aDC ) override
    {
        wxRect   rect = GetClientRect();
        wxColour accent = ModernUiAccentColour();
        wxColour tile = ModernUiCardColour();

        if( m_hover || m_pressed )
            tile = ModernUiMix( tile, GetForegroundColour(), m_pressed ? 0.10 : 0.05 );

        if( m_primary )
            tile = ModernUiMix( tile, accent, 0.14 );

        ModernUiDrawRoundedRect( aDC, rect, FromDIP( 8 ), tile,
                                   m_primary ? accent
                                             : ModernUiMix( tile, GetForegroundColour(), 0.08 ) );

        int    pad = FromDIP( 18 );
        wxSize iconSize = m_icon.GetPreferredLogicalSizeFor( this );

        aDC.DrawBitmap( m_icon.GetBitmapFor( this ), pad, ( rect.height - iconSize.y ) / 2, true );

        int x = pad + iconSize.x + FromDIP( 14 );
        int width = rect.width - x - pad;

        wxFont bold = GetFont();
        bold.MakeBold();

        int line = GetCharHeight();
        int y = ( rect.height - 2 * line - FromDIP( 2 ) ) / 2;

        aDC.SetFont( bold );
        aDC.SetTextForeground( GetForegroundColour() );
        aDC.DrawText( wxControl::Ellipsize( m_title, aDC, wxELLIPSIZE_END, width ), x, y );

        aDC.SetFont( GetFont() );
        aDC.SetTextForeground( grey() );
        aDC.DrawText( wxControl::Ellipsize( m_description, aDC, wxELLIPSIZE_END, width ), x,
                      y + line + FromDIP( 2 ) );
    }

private:
    wxBitmapBundle m_icon;
    wxString       m_title;
    wxString       m_description;
    bool           m_primary;
};


/// Row of the recent projects: icon, name, path, date, state.
class RECENT_ROW : public HOME_ITEM
{
public:
    RECENT_ROW( wxWindow* aParent, const wxFileName& aFile, bool aCurrent ) :
            HOME_ITEM( aParent ),
            m_file( aFile ),
            m_current( aCurrent ),
            m_exists( aFile.FileExists() )
    {
        SetToolTip( aFile.GetFullPath() );

        if( m_exists )
            m_date = relativeDate( aFile.GetModificationTime() );
    }

protected:
    wxSize DoGetBestSize() const override { return wxSize( FromDIP( 400 ), FromDIP( 46 ) ); }

    void draw( wxDC& aDC ) override
    {
        wxRect rect = GetClientRect();

        if( m_hover && IsEnabled() )
            ModernUiDrawRoundedRect( aDC, rect, FromDIP( 6 ), fill( 0.0 ) );

        int            pad = FromDIP( 12 );
        wxBitmapBundle icon = KiBitmapBundleDef( BITMAPS::icon_kicad_24, 24 );
        wxSize         iconSize = icon.GetPreferredLogicalSizeFor( this );

        aDC.DrawBitmap( icon.GetBitmapFor( this ), pad, ( rect.height - iconSize.y ) / 2, true );

        // Columns: name | path | date | state
        int x = pad + iconSize.x + pad;
        int right = rect.width - pad;
        int stateX = right - FromDIP( 90 );
        int dateX = stateX - FromDIP( 100 );
        int pathX = x + std::max( FromDIP( 180 ), ( dateX - x ) * 2 / 5 );
        int y = ( rect.height - GetCharHeight() ) / 2;

        wxFont bold = GetFont();
        bold.MakeBold();

        aDC.SetFont( bold );
        aDC.SetTextForeground( m_exists ? GetForegroundColour() : grey() );
        aDC.DrawText( wxControl::Ellipsize( m_file.GetName(), aDC, wxELLIPSIZE_END,
                                            pathX - x - pad ), x, y );

        aDC.SetFont( GetFont() );
        aDC.SetTextForeground( grey() );

        wxString path = m_file.GetPath();

        if( !m_exists )
            path = _( "missing" ) + wxS( "  ·  " ) + path;

        aDC.DrawText( wxControl::Ellipsize( path, aDC, wxELLIPSIZE_MIDDLE, dateX - pathX - pad ),
                      pathX, y );
        aDC.DrawText( wxControl::Ellipsize( m_date, aDC, wxELLIPSIZE_END, stateX - dateX - pad ),
                      dateX, y );

        // State: a dot and "Open" (accent) for the open project, "Project" otherwise
        wxColour dot = m_current ? ModernUiAccentColour() : grey();
        int      radius = FromDIP( 3 );

        aDC.SetPen( *wxTRANSPARENT_PEN );
        aDC.SetBrush( wxBrush( dot ) );
        aDC.DrawCircle( stateX + radius, rect.height / 2, radius );

        aDC.SetTextForeground( m_current ? ModernUiAccentColour() : grey() );
        aDC.DrawText( m_current ? _( "Open" ) : _( "Project" ), stateX + 3 * radius + FromDIP( 4 ),
                      y );
    }

private:
    wxFileName m_file;
    wxString   m_date;
    bool       m_current;
    bool       m_exists;
};


HOME_PANEL::HOME_PANEL( wxWindow* aParent, KICAD_MANAGER_FRAME* aFrame ) :
        wxPanel( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
        m_frame( aFrame ),
        m_sideCard( nullptr ),
        m_sideArea( nullptr ),
        m_side( nullptr ),
        m_main( nullptr ),
        m_recentCard( nullptr ),
        m_recentContent( nullptr ),
        m_timer( this )
{
    // The cards on the window background, as the panes of the editors
    SetBackgroundColour( ModernUiBaseColour() );

    int gap = FromDIP( MODERN_UI_DOCK_ART::GAP );

    // Side menu: a card down the left side
    m_sideCard = new MODERN_UI_CARD( this, wxEmptyString, 8 );
    m_sideArea = new MODERN_UI_SCROLL_AREA( m_sideCard );
    m_side = m_sideArea->GetTarget();
    m_sideCard->GetContentSizer()->Add( m_sideArea, 1, wxEXPAND );

    // Start: title, the "New" tiles, the recent projects
    m_main = new wxScrolledWindow( this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                   wxVSCROLL | wxBORDER_NONE );
    m_main->SetScrollRate( 0, FromDIP( 16 ) );
    m_main->SetBackgroundColour( ModernUiBaseColour() );

    wxBoxSizer* main = new wxBoxSizer( wxVERTICAL );
    int         margin = FromDIP( 32 );
    wxColour    grey = ModernUiMix( ModernUiBaseColour(), GetForegroundColour(), 0.55 );

    auto heading =
            [&]( const wxString& aText, double aScale, int aTop )
            {
                wxStaticText* text = new wxStaticText( m_main, wxID_ANY, aText );
                setFontScale( text, aScale, true );
                main->Add( text, 0, wxTOP, aTop );
                return text;
            };

    heading( _( "Start" ), 2.0, margin );

    wxStaticText* subtitle = new wxStaticText(
            m_main, wxID_ANY,
            _( "Create a project, open a recent one or import one from another EDA tool." ) );
    subtitle->SetForegroundColour( grey );
    main->Add( subtitle, 0, wxTOP, FromDIP( 4 ) );

    heading( _( "New" ), 1.2, FromDIP( 24 ) );

    wxGridSizer* tiles = new wxGridSizer( 1, 4, FromDIP( 12 ), FromDIP( 12 ) );

    auto tile =
            [&]( BITMAPS aIcon, const wxString& aTitle, const wxString& aDescription,
                 bool aPrimary, const wxString& aTooltip, std::function<void( wxWindow* )> aOnClick )
            {
                START_TILE* button = new START_TILE( m_main, aIcon, aTitle, aDescription,
                                                     aPrimary );
                button->SetToolTip( aTooltip );
                button->Bind( wxEVT_BUTTON,
                              [button, aOnClick]( wxCommandEvent& ) { aOnClick( button ); } );
                tiles->Add( button, 1, wxEXPAND );
            };

    tile( BITMAPS::new_project, _( "New project" ), _( "Empty · opens in Schematic" ), true,
          _( "Create an empty project and open its schematic" ),
          [this]( wxWindow* ) { m_frame->CallAfter( [this]() { newBlankProject(); } ); } );

    tile( BITMAPS::new_project_from_template, _( "New from template..." ),
          _( "Template · opens in Schematic" ), false,
          KICAD_MANAGER_ACTIONS::newProject.GetTooltip(),
          [this]( wxWindow* ) { runAction( KICAD_MANAGER_ACTIONS::newProject, true ); } );

    tile( BITMAPS::open_project, _( "Open..." ),
          wxString::Format( _( "A .kicad_pro project (%s)" ),
                            hotkeyText( KICAD_MANAGER_ACTIONS::openProject ) ),
          false, KICAD_MANAGER_ACTIONS::openProject.GetTooltip(),
          [this]( wxWindow* ) { runAction( KICAD_MANAGER_ACTIONS::openProject, true ); } );

    tile( BITMAPS::import_project, _( "Import..." ),
          _( "Altium, EAGLE, EasyEDA, CADSTAR..." ), false,
          _( "Import a project of another EDA tool" ),
          [this]( wxWindow* aButton ) { popupImportMenu( aButton ); } );

    main->Add( tiles, 0, wxEXPAND | wxTOP, FromDIP( 12 ) );

    heading( _( "Recent" ), 1.2, FromDIP( 28 ) );

    m_recentCard = new MODERN_UI_CARD( m_main, wxEmptyString, 6 );
    m_recentContent = m_recentCard->GetContentSizer();
    main->Add( m_recentCard, 0, wxEXPAND | wxTOP, FromDIP( 12 ) );

    main->AddSpacer( margin );

    wxBoxSizer* outer = new wxBoxSizer( wxVERTICAL );
    outer->Add( main, 1, wxEXPAND | wxLEFT | wxRIGHT, margin );
    m_main->SetSizer( outer );

    wxBoxSizer* sizer = new wxBoxSizer( wxHORIZONTAL );
    sizer->Add( m_sideCard, 0, wxEXPAND | wxALL, gap );
    sizer->Add( m_main, 1, wxEXPAND | wxTOP | wxBOTTOM | wxRIGHT, gap );
    SetSizer( sizer );

    Bind( wxEVT_TIMER, [this]( wxTimerEvent& ) { UpdateContent(); } );
    m_timer.Start( UPDATE_PERIOD_MS );

    UpdateContent();
}


HOME_PANEL::~HOME_PANEL()
{
    m_timer.Stop();
}


bool HOME_PANEL::isProjectOpen() const
{
    PROJECT& prj = m_frame->Prj();
    return !prj.IsNullProject() && !prj.GetProjectFullName().IsEmpty();
}


void HOME_PANEL::runAction( const TOOL_ACTION& aAction, bool aOpenEditor )
{
    // After the click is processed: the action may load a project and rebuild this page
    const TOOL_ACTION* action = &aAction;

    m_frame->CallAfter(
            [this, action, aOpenEditor]()
            {
                wxString before = m_frame->Prj().GetProjectFullName();

                m_frame->GetToolManager()->RunAction( *action );

                if( aOpenEditor && isProjectOpen()
                    && m_frame->Prj().GetProjectFullName() != before )
                {
                    openEditor();
                }

                UpdateContent();
            } );
}


void HOME_PANEL::newBlankProject()
{
    // As KICAD_MANAGER_CONTROL::newProjectDirectory(), without the template selector
    wxFileDialog dlg( m_frame, _( "Create New Project" ), m_frame->GetMruPath(), wxEmptyString,
                      FILEEXT::ProjectFileWildcard(), wxFD_SAVE | wxFD_OVERWRITE_PROMPT );

    dlg.AddShortcut( PATHS::GetDefaultUserProjectsPath() );

    FILEDLG_NEW_PROJECT newProjectHook;
    dlg.SetCustomizeHook( newProjectHook );

    KIPLATFORM::UI::AllowNetworkFileSystems( &dlg );

    if( dlg.ShowModal() == wxID_CANCEL )
        return;

    wxFileName pro( dlg.GetPath() );

    if( !pro.GetExt().IsEmpty() && pro.GetExt().ToStdString() != FILEEXT::ProjectFileExtension )
        pro.SetName( pro.GetName() + wxT( "." ) + pro.GetExt() );

    pro.SetExt( FILEEXT::ProjectFileExtension );

    if( !pro.IsAbsolute() )
        pro.MakeAbsolute();

    if( newProjectHook.GetCreateNewDir() )
        pro.AppendDir( pro.GetName() );

    if( !pro.DirExists() )
    {
        if( !pro.Mkdir() )
        {
            DisplayErrorMessage( m_frame,
                                 wxString::Format( _( "Folder '%s' could not be created.\n\n"
                                                      "Make sure you have write permissions and "
                                                      "try again." ),
                                                   pro.GetPath() ) );
            return;
        }
    }
    else if( wxDir( pro.GetPath() ).HasFiles() )
    {
        if( !IsOK( m_frame, _( "The selected folder is not empty.  It is recommended that you "
                               "create projects in their own empty folder.\n\n"
                               "Do you want to continue?" ) ) )
        {
            return;
        }
    }

    m_frame->CreateNewProject( pro );

    if( m_frame->LoadProject( pro ) )
        openEditor();

    UpdateContent();
}


void HOME_PANEL::openRecent( const wxString& aPath )
{
    m_frame->CallAfter(
            [this, aPath]()
            {
                KICAD_SHELL* shell = m_frame->GetShell();

                if( aPath == m_frame->Prj().GetProjectFullName() )
                {
                    if( shell && !shell->LastEditorName().IsEmpty() )
                        shell->ShowLastEditor();
                    else
                        openEditor();
                }
                else if( wxFileName::FileExists( aPath ) && m_frame->LoadProject( aPath ) )
                {
                    openEditor();
                }

                UpdateContent();
            } );
}


void HOME_PANEL::openEditor()
{
    if( !isProjectOpen() )
        return;

    wxFileName sch( m_frame->Prj().GetProjectFullName() );
    sch.SetExt( FILEEXT::KiCadSchematicFileExtension );

    wxFileName pcb( m_frame->Prj().GetProjectFullName() );
    pcb.SetExt( FILEEXT::KiCadPcbFileExtension );

    if( !sch.FileExists() && pcb.FileExists() )
        m_frame->GetToolManager()->RunAction( KICAD_MANAGER_ACTIONS::editPCB );
    else
        m_frame->GetToolManager()->RunAction( KICAD_MANAGER_ACTIONS::editSchematic );
}


void HOME_PANEL::popupImportMenu( wxWindow* aButton )
{
    // The menu events go up to the frame, which imports the project (and opens its editors)
    wxMenu menu;

    menu.Append( ID_IMPORT_ALTIUM_PROJECT, _( "Altium Project..." ) );
    menu.Append( ID_IMPORT_CADSTAR_ARCHIVE_PROJECT, _( "CADSTAR Project..." ) );
    menu.Append( ID_IMPORT_EAGLE_PROJECT, _( "EAGLE Project..." ) );
    menu.Append( ID_IMPORT_EASYEDA_PROJECT, _( "EasyEDA (JLCEDA) Std Backup..." ) );
    menu.Append( ID_IMPORT_EASYEDAPRO_PROJECT, _( "EasyEDA (JLCEDA) Pro Project..." ) );
    menu.Append( ID_IMPORT_PADS_PROJECT, _( "PADS Project..." ) );
    menu.Append( ID_IMPORT_GEDA_PROJECT, _( "gEDA / Lepton EDA Project..." ) );

    aButton->PopupMenu( &menu, 0, aButton->GetSize().y );
}


wxString HOME_PANEL::contentSignature() const
{
    wxString signature = m_frame->Prj().GetProjectFullName();

    if( KICAD_SHELL* shell = m_frame->GetShell() )
        signature << wxS( "|" ) << shell->LastEditorName();

    FILE_HISTORY& history = m_frame->GetFileHistory();

    for( size_t ii = 0; ii < history.GetCount() && ii < MAX_RECENT; ++ii )
    {
        wxFileName file( history.GetHistoryFile( ii ) );
        signature << wxS( "|" ) << file.GetFullPath();

        if( file.FileExists() )
            signature << wxS( ":" ) << relativeDate( file.GetModificationTime() );
    }

    return signature;
}


void HOME_PANEL::UpdateContent()
{
    wxString signature = contentSignature();

    if( signature == m_signature )
        return;

    m_signature = signature;

    Freeze();
    buildSide();
    buildRecent();
    Layout();
    m_main->FitInside();
    Thaw();
}


void HOME_PANEL::buildSide()
{
    wxSizer* sizer = m_side->GetSizer();
    sizer->Clear( true );

    wxColour grey = ModernUiMix( ModernUiCardColour(), GetForegroundColour(), 0.55 );
    int      small = FromDIP( 2 );

    // KiCad and its version
    wxBoxSizer* logo = new wxBoxSizer( wxHORIZONTAL );
    wxStaticText* name = new wxStaticText( m_side, wxID_ANY, wxS( "KiCad" ) );
    setFontScale( name, 1.3, true );
    wxStaticText* version = new wxStaticText( m_side, wxID_ANY, GetMajorMinorVersion() );
    version->SetForegroundColour( grey );
    logo->Add( name, 0, wxALIGN_BOTTOM );
    logo->Add( version, 0, wxALIGN_BOTTOM | wxLEFT | wxBOTTOM, FromDIP( 6 ) );
    sizer->Add( logo, 0, wxLEFT | wxTOP | wxBOTTOM, FromDIP( 12 ) );

    auto item =
            [&]( const wxString& aLabel, const wxString& aHotkey, std::function<void()> aOnClick,
                 bool aEnabled = true, bool aSelected = false )
            {
                SIDE_ITEM* entry = new SIDE_ITEM( m_side, aLabel, aHotkey, aSelected );
                entry->Enable( aEnabled );

                if( aOnClick )
                    entry->Bind( wxEVT_BUTTON, [aOnClick]( wxCommandEvent& ) { aOnClick(); } );

                sizer->Add( entry, 0, wxEXPAND | wxTOP, small );
                return entry;
            };

    auto action =
            [&]( const TOOL_ACTION& aAction, const wxString& aLabel, bool aEnabled = true )
            {
                const TOOL_ACTION* act = &aAction;
                SIDE_ITEM*         entry = item( aLabel, hotkeyText( aAction ),
                                                 [this, act]() { runAction( *act ); }, aEnabled );
                entry->SetToolTip( aAction.GetTooltip() );
            };

    auto separator =
            [&]()
            {
                wxPanel* line = new wxPanel( m_side, wxID_ANY, wxDefaultPosition,
                                             wxSize( -1, FromDIP( 1 ) ) );
                line->SetBackgroundColour( ModernUiMix( ModernUiCardColour(),
                                                          GetForegroundColour(), 0.15 ) );
                sizer->Add( line, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM,
                            FromDIP( 7 ) );
            };

    // Back to the editor displayed before Home
    KICAD_SHELL* shell = m_frame->GetShell();
    wxString     last = shell ? shell->LastEditorName() : wxString();

    if( !last.IsEmpty() )
    {
        item( wxString::Format( _( "‹  Back to %s" ), last ), wxEmptyString,
              [this]()
              {
                  m_frame->CallAfter(
                          [this]()
                          {
                              if( KICAD_SHELL* aShell = m_frame->GetShell() )
                                  aShell->ShowLastEditor();
                          } );
              } );

        separator();
    }

    bool project = isProjectOpen();

    item( _( "Start" ), wxEmptyString, nullptr, true, true );

    item( _( "New Project" ), wxEmptyString,
          [this]() { m_frame->CallAfter( [this]() { newBlankProject(); } ); } );
    action( KICAD_MANAGER_ACTIONS::newProject, _( "New from Template" ) );
    action( KICAD_MANAGER_ACTIONS::openProject, _( "Open Project" ) );
    action( KICAD_MANAGER_ACTIONS::newFromRepository, _( "Clone from Repository" ) );

    separator();

    action( ACTIONS::saveAs, _( "Save Project As" ), project );
    action( KICAD_MANAGER_ACTIONS::archiveProject, _( "Archive Project" ), project );
    action( KICAD_MANAGER_ACTIONS::unarchiveProject, _( "Unarchive Project" ), project );
    action( KICAD_MANAGER_ACTIONS::openProjectDirectory, _( "Open Project Folder" ), project );
    action( KICAD_MANAGER_ACTIONS::restoreLocalHistory, _( "Restore from History" ), project );
    action( KICAD_MANAGER_ACTIONS::closeProject, _( "Close Project" ), project );

    separator();

    action( KICAD_MANAGER_ACTIONS::viewGerbers, _( "Gerber Viewer" ) );
    action( KICAD_MANAGER_ACTIONS::convertImage, _( "Image Converter" ) );
    action( KICAD_MANAGER_ACTIONS::showCalculator, _( "Calculator Tools" ) );
    action( KICAD_MANAGER_ACTIONS::editDrawingSheet, _( "Drawing Sheet Editor" ) );
    action( KICAD_MANAGER_ACTIONS::showPluginManager, _( "Plugin and Content Manager" ) );

    separator();

    action( ACTIONS::openPreferences, _( "Preferences" ) );
    action( ACTIONS::configurePaths, _( "Configure Paths" ) );
    action( ACTIONS::showSymbolLibTable, _( "Symbol Libraries" ) );
    action( ACTIONS::showFootprintLibTable, _( "Footprint Libraries" ) );

    separator();

    action( ACTIONS::gettingStarted, _( "Getting Started" ) );
    action( ACTIONS::help, _( "Help" ) );
    action( ACTIONS::listHotKeys, _( "Keyboard Shortcuts" ) );
    action( ACTIONS::about, _( "About KiCad" ) );
    action( ACTIONS::quit, _( "Exit" ) );

    sizer->AddSpacer( FromDIP( 8 ) );

    // As wide as the widest item, the scroll bar beside it
    m_sideArea->ContentChanged();
    m_sideCard->Layout();
    Layout();
}


void HOME_PANEL::buildRecent()
{
    m_recentContent->Clear( true );

    FILE_HISTORY& history = m_frame->GetFileHistory();
    wxString      current = isProjectOpen() ? m_frame->Prj().GetProjectFullName() : wxString();

    std::vector<wxString> paths;

    // The open project first
    if( !current.IsEmpty() )
        paths.push_back( current );

    for( size_t ii = 0; ii < history.GetCount() && paths.size() < MAX_RECENT; ++ii )
    {
        wxString path = history.GetHistoryFile( ii );

        if( std::find( paths.begin(), paths.end(), path ) == paths.end() )
            paths.push_back( path );
    }

    for( const wxString& path : paths )
    {
        RECENT_ROW* row = new RECENT_ROW( m_recentCard, wxFileName( path ), path == current );

        row->Bind( wxEVT_BUTTON, [this, path]( wxCommandEvent& ) { openRecent( path ); } );

        m_recentContent->Add( row, 0, wxEXPAND );
    }

    if( paths.empty() )
    {
        wxStaticText* none = new wxStaticText( m_recentCard, wxID_ANY,
                                               _( "No recent projects." ) );
        m_recentContent->Add( none, 0, wxALL, FromDIP( 10 ) );
    }

    m_recentCard->Layout();
}
