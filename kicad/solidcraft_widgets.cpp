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

#include "solidcraft_widgets.h"
#include "solidcraft_theme.h"

#include <algorithm>

#include <wx/dcbuffer.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/graphics.h>
#include <wx/renderer.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>


wxColour SolidCraftMix( const wxColour& aBase, const wxColour& aOther, double aRatio )
{
    auto channel =
            [&]( unsigned char a, unsigned char b )
            {
                return (unsigned char) ( a + ( b - a ) * aRatio );
            };

    return wxColour( channel( aBase.Red(), aOther.Red() ),
                     channel( aBase.Green(), aOther.Green() ),
                     channel( aBase.Blue(), aOther.Blue() ) );
}


wxColour SolidCraftCardColour()
{
    return wxSystemSettings::GetColour( wxSYS_COLOUR_BTNFACE );
}


wxColour SolidCraftBaseColour()
{
    return SOLIDCRAFT_COLOURS::BACKGROUND;
}


wxColour SolidCraftAccentColour()
{
    return SOLIDCRAFT_COLOURS::PURPLE;
}


void SolidCraftFillBetween( wxDC& aDC, const wxRect& aOuter, double aOuterRadius,
                            const wxRect& aInner, double aInnerRadius, const wxColour& aColour )
{
    wxGraphicsContext* gc = nullptr;

    if( wxMemoryDC* memoryDC = dynamic_cast<wxMemoryDC*>( &aDC ) )
        gc = wxGraphicsContext::Create( *memoryDC );
    else if( wxWindowDC* windowDC = dynamic_cast<wxWindowDC*>( &aDC ) )
        gc = wxGraphicsContext::Create( *windowDC );

    if( !gc )
    {
        // Plain: the four bands
        aDC.SetPen( *wxTRANSPARENT_PEN );
        aDC.SetBrush( wxBrush( aColour ) );
        aDC.DrawRectangle( aOuter.x, aOuter.y, aOuter.width, aInner.y - aOuter.y );
        aDC.DrawRectangle( aOuter.x, aInner.GetBottom() + 1, aOuter.width,
                           aOuter.GetBottom() - aInner.GetBottom() );
        aDC.DrawRectangle( aOuter.x, aInner.y, aInner.x - aOuter.x, aInner.height );
        aDC.DrawRectangle( aInner.GetRight() + 1, aInner.y, aOuter.GetRight() - aInner.GetRight(),
                           aInner.height );
        return;
    }

    auto addRect =
            [&]( wxGraphicsPath& aPath, const wxRect& aRect, double aRadius )
            {
                if( aRadius > 0 )
                    aPath.AddRoundedRectangle( aRect.x, aRect.y, aRect.width, aRect.height, aRadius );
                else
                    aPath.AddRectangle( aRect.x, aRect.y, aRect.width, aRect.height );
            };

    wxGraphicsPath path = gc->CreatePath();
    addRect( path, aOuter, aOuterRadius );
    addRect( path, aInner, aInnerRadius );

    gc->SetAntialiasMode( wxANTIALIAS_DEFAULT );
    gc->SetPen( *wxTRANSPARENT_PEN );
    gc->SetBrush( wxBrush( aColour ) );
    gc->FillPath( path, wxODDEVEN_RULE );

    delete gc;
}


int SolidCraftCardRadius( const wxWindow* aWindow )
{
    return aWindow->FromDIP( 8 );
}


void SolidCraftDrawRoundedRect( wxDC& aDC, const wxRect& aRect, double aRadius,
                                const wxColour& aFill, const wxColour& aBorder )
{
    wxGraphicsContext* gc = nullptr;

    if( wxMemoryDC* memoryDC = dynamic_cast<wxMemoryDC*>( &aDC ) )
        gc = wxGraphicsContext::Create( *memoryDC );
    else if( wxWindowDC* windowDC = dynamic_cast<wxWindowDC*>( &aDC ) )
        gc = wxGraphicsContext::Create( *windowDC );

    if( !gc )
    {
        aDC.SetBrush( wxBrush( aFill ) );
        aDC.SetPen( aBorder.IsOk() ? wxPen( aBorder ) : wxPen( aFill ) );
        aDC.DrawRoundedRectangle( aRect, aRadius );
        return;
    }

    gc->SetAntialiasMode( wxANTIALIAS_DEFAULT );
    gc->SetBrush( wxBrush( aFill ) );

    if( aBorder.IsOk() )
    {
        gc->SetPen( wxPen( aBorder ) );
        gc->DrawRoundedRectangle( aRect.x + 0.5, aRect.y + 0.5, aRect.width - 1,
                                  aRect.height - 1, aRadius );
    }
    else
    {
        gc->SetPen( *wxTRANSPARENT_PEN );
        gc->DrawRoundedRectangle( aRect.x, aRect.y, aRect.width, aRect.height, aRadius );
    }

    delete gc;
}


SOLIDCRAFT_CARD::SOLIDCRAFT_CARD( wxWindow* aParent, const wxString& aTitle, int aPadding ) :
        wxPanel( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                 wxTAB_TRAVERSAL | wxBORDER_NONE | wxFULL_REPAINT_ON_RESIZE ),
        m_content( nullptr )
{
    SetBackgroundStyle( wxBG_STYLE_PAINT );
    SetBackgroundColour( SolidCraftCardColour() );

    int         pad = FromDIP( aPadding );
    wxBoxSizer* sizer = new wxBoxSizer( wxVERTICAL );

    if( !aTitle.IsEmpty() )
    {
        wxStaticText* title = new wxStaticText( this, wxID_ANY, aTitle );
        wxFont        font = title->GetFont();

        font.SetFractionalPointSize( font.GetFractionalPointSize() * 1.25 );
        title->SetFont( font.MakeBold() );
        sizer->Add( title, 0, wxLEFT | wxRIGHT | wxTOP, pad );
    }

    m_content = new wxBoxSizer( wxVERTICAL );
    sizer->Add( m_content, 1, wxEXPAND | wxALL, pad );

    SetSizer( sizer );

    Bind( wxEVT_PAINT, &SOLIDCRAFT_CARD::onPaint, this );
}


void SOLIDCRAFT_CARD::onPaint( wxPaintEvent& aEvent )
{
    wxAutoBufferedPaintDC dc( this );

    dc.SetBackground( wxBrush( GetParent()->GetBackgroundColour() ) );
    dc.Clear();

    SolidCraftDrawRoundedRect( dc, GetClientRect(), SolidCraftCardRadius( this ),
                               GetBackgroundColour() );
}


SHELL_BUTTON::SHELL_BUTTON( wxWindow* aParent, const wxString& aLabel, bool aDropDown,
                            bool aVertical ) :
        wxControl( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
        m_dropDown( aDropDown ),
        m_vertical( aVertical ),
        m_checked( false ),
        m_accent( false ),
        m_leftAligned( false ),
        m_hover( false ),
        m_pressed( false )
{
    SetBackgroundStyle( wxBG_STYLE_PAINT );
    wxControl::SetLabel( aLabel );

    Bind( wxEVT_PAINT, &SHELL_BUTTON::onPaint, this );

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

    auto onDown =
            [this]( wxMouseEvent& aEvent )
            {
                m_pressed = true;
                Refresh();
            };

    Bind( wxEVT_LEFT_DOWN, onDown );
    Bind( wxEVT_LEFT_DCLICK, onDown );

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


void SHELL_BUTTON::SetLabel( const wxString& aLabel )
{
    wxControl::SetLabel( aLabel );
    InvalidateBestSize();
    Refresh();
}


void SHELL_BUTTON::SetBitmap( const wxBitmapBundle& aBitmap )
{
    m_bitmap = aBitmap;
    InvalidateBestSize();
    Refresh();
}


void SHELL_BUTTON::SetChecked( bool aChecked )
{
    if( m_checked != aChecked )
    {
        m_checked = aChecked;
        Refresh();
    }
}


void SHELL_BUTTON::SetAccent( bool aAccent )
{
    m_accent = aAccent;
    Refresh();
}


void SHELL_BUTTON::SetLeftAligned( bool aLeft )
{
    m_leftAligned = aLeft;
    Refresh();
}


wxSize SHELL_BUTTON::bitmapSize() const
{
    return m_bitmap.IsOk() ? m_bitmap.GetPreferredLogicalSizeFor( this ) : wxSize( 0, 0 );
}


wxSize SHELL_BUTTON::textSize() const
{
    if( GetLabel().IsEmpty() )
        return wxSize( 0, GetCharHeight() );

    wxClientDC dc( const_cast<SHELL_BUTTON*>( this ) );
    dc.SetFont( GetFont() );
    return dc.GetMultiLineTextExtent( GetLabel() );
}


wxSize SHELL_BUTTON::DoGetBestSize() const
{
    wxSize bitmap = bitmapSize();
    wxSize text = textSize();

    if( m_vertical )
    {
        int line = text.x + ( m_dropDown ? gap() / 2 + arrowWidth() : 0 );

        return wxSize( padding() + std::max( bitmap.x, line ) + padding(),
                       FromDIP( 4 ) + bitmap.y + gap() / 2 + text.y + FromDIP( 4 ) );
    }

    int width = padding() + bitmap.x + text.x + padding();

    if( bitmap.x )
        width += gap();

    if( m_dropDown )
        width += gap() + arrowWidth();

    return wxSize( width, std::max( bitmap.y, text.y ) + FromDIP( 8 ) );
}


void SHELL_BUTTON::onPaint( wxPaintEvent& aEvent )
{
    wxAutoBufferedPaintDC dc( this );
    wxRect                rect = GetClientRect();
    wxColour              bg = GetParent()->GetBackgroundColour();
    wxColour              accent = SolidCraftAccentColour();

    dc.SetBackground( wxBrush( bg ) );
    dc.Clear();

    if( m_accent || m_checked || m_pressed || m_hover )
    {
        double ratio = 0.15;

        if( m_accent )
            ratio = m_pressed ? 0.55 : m_hover ? 0.40 : 0.28;
        else if( m_pressed )
            ratio = 0.45;
        else if( m_checked )
            ratio = 0.30;

        wxColour fill = SolidCraftMix( bg, accent, ratio );
        bool     border = m_accent || m_checked;

        SolidCraftDrawRoundedRect( dc, rect, FromDIP( 6 ), fill,
                                   border ? SolidCraftMix( bg, accent, 0.75 ) : wxNullColour );
    }

    wxSize text = textSize();

    dc.SetFont( GetFont() );
    dc.SetTextForeground( IsEnabled() ? GetForegroundColour()
                                      : wxSystemSettings::GetColour( wxSYS_COLOUR_GRAYTEXT ) );

    if( m_vertical )
    {
        wxSize bitmap = bitmapSize();
        int    top = ( rect.height - ( bitmap.y + gap() / 2 + text.y ) ) / 2;
        int    line = text.x + ( m_dropDown ? gap() / 2 + arrowWidth() : 0 );
        int    x = ( rect.width - line ) / 2;

        if( m_bitmap.IsOk() )
        {
            dc.DrawBitmap( m_bitmap.GetBitmapFor( this ), ( rect.width - bitmap.x ) / 2, top,
                           true );
        }

        top += bitmap.y + gap() / 2;
        dc.DrawText( GetLabel(), x, top );

        if( m_dropDown )
        {
            wxRect arrow( x + text.x + gap() / 2, top, arrowWidth(), text.y );
            wxRendererNative::Get().DrawDropArrow( this, dc, arrow );
        }

        return;
    }

    wxSize bitmap = bitmapSize();
    int    content = bitmap.x + ( bitmap.x ? gap() : 0 ) + text.x;
    int    x = padding();

    if( !m_leftAligned && !m_dropDown )
        x = std::max( padding(), ( rect.width - content ) / 2 );

    if( m_bitmap.IsOk() )
    {
        dc.DrawBitmap( m_bitmap.GetBitmapFor( this ), x, ( rect.height - bitmap.y ) / 2, true );
        x += bitmap.x + gap();
    }

    dc.DrawText( GetLabel(), x, ( rect.height - text.y ) / 2 );

    if( m_dropDown )
    {
        wxRect arrow( rect.width - padding() - arrowWidth(), 0, arrowWidth(), rect.height );
        wxRendererNative::Get().DrawDropArrow( this, dc, arrow );
    }
}
