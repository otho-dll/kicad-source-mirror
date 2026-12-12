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

#ifndef MODERN_UI_WIDGETS_H
#define MODERN_UI_WIDGETS_H

#include <wx/bmpbndl.h>
#include <wx/colour.h>
#include <wx/control.h>
#include <wx/panel.h>

#include <wx/scrolwin.h>

class wxDC;
class wxSizer;


/// Space between the cards, and between the cards and the window edges, in DIP.
const int MODERN_UI_GAP = 4;

/// @return \a aBase moved towards \a aOther by \a aRatio (0..1).
wxColour ModernUiMix( const wxColour& aBase, const wxColour& aOther, double aRatio );

/// @return the colour of the cards (docks) of the single-window UI: the default panel colour.
wxColour ModernUiCardColour();

/// @return the colour of the window background between the cards (darker than the cards).
wxColour ModernUiBaseColour();

/// @return the accent colour (important buttons, the displayed workspace, checked items).
wxColour ModernUiAccentColour();

/// @return the colour of the subtle 1 px outline of the cards.
wxColour ModernUiOutlineColour();

/// Draw the 1 px outline of a card (\a aRect, rounded with \a aRadius) in the outline colour.
void ModernUiDrawOutline( wxDC& aDC, const wxRect& aRect, double aRadius );

/// Fill the area between \a aOuter and \a aInner (rounded with the given radii; 0: square).
void ModernUiFillBetween( wxDC& aDC, const wxRect& aOuter, double aOuterRadius,
                            const wxRect& aInner, double aInnerRadius, const wxColour& aColour );

/// @return the corner radius of the cards.
int ModernUiCardRadius( const wxWindow* aWindow );

/**
 * Draw an anti-aliased rounded rectangle (wxGraphicsContext; a plain one if the DC doesn't
 * support it).
 *
 * @param aBorder the outline colour; invalid: none.
 */
void ModernUiDrawRoundedRect( wxDC& aDC, const wxRect& aRect, double aRadius,
                                const wxColour& aFill, const wxColour& aBorder = wxNullColour );


/**
 * A card (dock) of the single-window UI: a rounded rectangle of the card colour on the
 * (darker) background of its parent, with an optional title.  Add the content to
 * GetContentSizer(); children get the card colour.
 */
class MODERN_UI_CARD : public wxPanel
{
public:
    /**
     * @param aTitle bold title at the top (empty: none).
     * @param aPadding space between the edge and the content, in DIP.
     */
    MODERN_UI_CARD( wxWindow* aParent, const wxString& aTitle = wxEmptyString,
                     int aPadding = 14 );

    wxSizer* GetContentSizer() const { return m_content; }

    bool AcceptsFocus() const override { return false; }

private:
    void onPaint( wxPaintEvent& aEvent );

    wxSizer* m_content;
};


/**
 * Vertically scrolled area with a thin scroll bar in the style of the cards.
 *
 * The native scroll bar (dark mode: black and wide, over the content) is kept, so the mouse
 * wheel and the keyboard scroll as usual, but it is outside a clipping panel.  Add the content
 * to GetTarget() (it has a vertical box sizer), then call ContentChanged().
 */
class MODERN_UI_SCROLL_AREA : public wxPanel
{
public:
    MODERN_UI_SCROLL_AREA( wxWindow* aParent );

    wxScrolledWindow* GetTarget() const { return m_target; }

    /// Fit the scrolled size and the minimum width to the content, update the scroll bar.
    void ContentChanged();

private:
    wxPanel*          m_clip;
    wxScrolledWindow* m_target;
    wxWindow*         m_bar;
};


/**
 * Flat button of the single-window UI: bitmap, label (may have several lines) and an optional
 * drop-down arrow; the bitmap left of the label, or above it (vertical).
 *
 * Drawn by hand: the native button with a bitmap doesn't size itself to its label and shows
 * the focus/default state, which we don't want here.  Sends wxEVT_BUTTON when clicked.
 */
class SHELL_BUTTON : public wxControl
{
public:
    SHELL_BUTTON( wxWindow* aParent, const wxString& aLabel, bool aDropDown,
                  bool aVertical = false );

    void SetLabel( const wxString& aLabel ) override;
    void SetBitmap( const wxBitmapBundle& aBitmap );

    /// Highlighted (as a selected tab).
    void SetChecked( bool aChecked );

    /// Always drawn with an accent background and border (an important button).
    void SetAccent( bool aAccent );

    /// Left-aligned content (list entries) instead of centered.
    void SetLeftAligned( bool aLeft );

    bool AcceptsFocus() const override { return false; }

protected:
    wxSize DoGetBestSize() const override;

private:
    int padding() const { return FromDIP( 6 ); }
    int gap() const { return FromDIP( 6 ); }
    int arrowWidth() const { return FromDIP( 10 ); }

    wxSize bitmapSize() const;
    wxSize textSize() const;

    void onPaint( wxPaintEvent& aEvent );

    wxBitmapBundle m_bitmap;
    bool           m_dropDown;
    bool           m_vertical;
    bool           m_checked;
    bool           m_accent;
    bool           m_leftAligned;
    bool           m_hover;
    bool           m_pressed;
};

#endif // MODERN_UI_WIDGETS_H
