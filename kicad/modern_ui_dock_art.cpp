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

#include "modern_ui_dock_art.h"
#include "modern_ui_widgets.h"

#include <algorithm>

#include <wx/aui/framemanager.h>
#include <wx/dc.h>
#include <wx/settings.h>


MODERN_UI_DOCK_ART::MODERN_UI_DOCK_ART() :
        WX_AUI_DOCK_ART()
{
    SetGapColour( ModernUiBaseColour() );
}


void MODERN_UI_DOCK_ART::SetCenterColour( const wxColour& aColour )
{
    m_centerColour = aColour;
}


void MODERN_UI_DOCK_ART::SetGapColour( const wxColour& aColour )
{
    m_gapColour = aColour;
    SetColour( wxAUI_DOCKART_BACKGROUND_COLOUR, aColour );
    SetColour( wxAUI_DOCKART_SASH_COLOUR, aColour );
}


int MODERN_UI_DOCK_ART::GetMetric( int aId )
{
    switch( aId )
    {
    // The sash is the gap between two cards; the pane border is the frame of the card
    case wxAUI_DOCKART_SASH_SIZE:        return GAP;
    case wxAUI_DOCKART_PANE_BORDER_SIZE: return FRAME;
    default:                             return WX_AUI_DOCK_ART::GetMetric( aId );
    }
}


int MODERN_UI_DOCK_ART::GetMetricForWindow( int aId, wxWindow* aWindow )
{
    switch( aId )
    {
    case wxAUI_DOCKART_SASH_SIZE:
    case wxAUI_DOCKART_PANE_BORDER_SIZE:
        return aWindow ? aWindow->FromDIP( GetMetric( aId ) ) : GetMetric( aId );

    default:
        return WX_AUI_DOCK_ART::GetMetricForWindow( aId, aWindow );
    }
}


void MODERN_UI_DOCK_ART::DrawSash( wxDC& aDC, wxWindow* aWindow, int aOrientation,
                                   const wxRect& aRect )
{
    aDC.SetPen( *wxTRANSPARENT_PEN );
    aDC.SetBrush( wxBrush( m_gapColour ) );
    aDC.DrawRectangle( aRect );
}


void MODERN_UI_DOCK_ART::DrawBackground( wxDC& aDC, wxWindow* aWindow, int aOrientation,
                                         const wxRect& aRect )
{
    aDC.SetPen( *wxTRANSPARENT_PEN );
    aDC.SetBrush( wxBrush( m_gapColour ) );
    aDC.DrawRectangle( aRect );
}


static wxColour cardColour( const wxAuiPaneInfo& aPane )
{
    if( aPane.window )
        return aPane.window->GetBackgroundColour();

    return ModernUiCardColour();
}


void MODERN_UI_DOCK_ART::DrawCaption( wxDC& aDC, wxWindow* aWindow, const wxString& aText,
                                      const wxRect& aRect, wxAuiPaneInfo& aPane )
{
    wxColour card = cardColour( aPane );

    aDC.SetPen( *wxTRANSPARENT_PEN );
    aDC.SetBrush( wxBrush( card ) );
    aDC.DrawRectangle( aRect );

    wxFont font = m_captionFont;
    font.MakeBold();

    aDC.SetFont( font );
    aDC.SetTextForeground( wxSystemSettings::GetColour( wxSYS_COLOUR_BTNTEXT ) );

    // Room for the pane buttons
    int buttons = 0;

    if( aPane.HasCloseButton() )
        buttons += aRect.height;

    if( aPane.HasMaximizeButton() )
        buttons += aRect.height;

    if( aPane.HasPinButton() )
        buttons += aRect.height;

    int    w, h;
    int    x = aRect.x + ( aWindow ? aWindow->FromDIP( 4 ) : 4 );
    wxRect clip( x, aRect.y, std::max( 0, aRect.GetRight() - buttons - x ), aRect.height );

    aDC.GetTextExtent( wxS( "ABCDEFHXfgkj" ), &w, &h );

    wxDCClipper clipper( aDC, clip );
    aDC.DrawText( aText, x, aRect.y + ( aRect.height - h ) / 2 );
}


void MODERN_UI_DOCK_ART::DrawBorder( wxDC& aDC, wxWindow* aWindow, const wxRect& aRect,
                                     wxAuiPaneInfo& aPane )
{
    int border = aWindow ? aWindow->FromDIP( FRAME ) : FRAME;
    int radius = aWindow ? ModernUiCardRadius( aWindow ) : 8;

    if( aRect.width <= 2 * border || aRect.height <= 2 * border )
        return;

    // The card fills the pane rectangle; the gaps are the sashes and the margin of the area
    wxRect card = aRect;
    wxRect inner = wxRect( aRect ).Deflate( border );

    // The canvas: a card of its own background colour
    wxColour colour = cardColour( aPane );

    if( aPane.dock_direction == wxAUI_DOCK_CENTER && m_centerColour.IsOk() )
        colour = m_centerColour;

    // Only the border: the caption and the window are inside it
    ModernUiFillBetween( aDC, aRect, 0, card, radius, m_gapColour );
    ModernUiFillBetween( aDC, card, radius, inner, 0, colour );
    ModernUiDrawOutline( aDC, card, radius );
}
