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

#ifndef MODERN_UI_DOCK_ART_H
#define MODERN_UI_DOCK_ART_H

#include "modern_ui_widgets.h"

#include <widgets/wx_aui_art_providers.h>


/**
 * AUI dock art of the single-window UI: the panes are separate cards (docks) with rounded
 * corners on the darker window background, with gaps between them.
 *
 * The pane border is the rounded frame of the card, the sash is the gap between cards; the
 * caption has the colour of the card.  Panes without a border (PaneBorder( false )) are drawn by themselves.
 */
class MODERN_UI_DOCK_ART : public WX_AUI_DOCK_ART
{
public:
    MODERN_UI_DOCK_ART();

    wxAuiDockArt* Clone() override
    {
        MODERN_UI_DOCK_ART* art = new MODERN_UI_DOCK_ART();
        art->SetGapColour( m_gapColour );
        art->SetCenterColour( m_centerColour );
        return art;
    }

    /// Colour of the space around the cards (the window background, or the canvas colour).
    void SetGapColour( const wxColour& aColour );
    const wxColour& GetGapColour() const { return m_gapColour; }

    /// Colour of the card of the center pane (the canvas background); invalid: its window's.
    void SetCenterColour( const wxColour& aColour );
    const wxColour& GetCenterColour() const { return m_centerColour; }

    int GetMetric( int aId ) override;
    int GetMetricForWindow( int aId, wxWindow* aWindow ) override;

    void DrawSash( wxDC& aDC, wxWindow* aWindow, int aOrientation, const wxRect& aRect ) override;

    void DrawBackground( wxDC& aDC, wxWindow* aWindow, int aOrientation,
                         const wxRect& aRect ) override;

    void DrawCaption( wxDC& aDC, wxWindow* aWindow, const wxString& aText, const wxRect& aRect,
                      wxAuiPaneInfo& aPane ) override;

    void DrawBorder( wxDC& aDC, wxWindow* aWindow, const wxRect& aRect,
                     wxAuiPaneInfo& aPane ) override;

    /// Space between the cards of the panes (the sash), in DIP.  The managed window has a
    /// margin of the same size (see KICAD_SHELL::ShellPlayerHosted()).
    static const int GAP = MODERN_UI_GAP;

    /// Width of the rounded frame of the card around the content of a pane, in DIP.
    static const int FRAME = 5;

private:
    wxColour m_gapColour;
    wxColour m_centerColour;
};

#endif // MODERN_UI_DOCK_ART_H
