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

#ifndef SOLIDCRAFT_CONTROLS_H
#define SOLIDCRAFT_CONTROLS_H

#include <vector>

#include <wx/panel.h>
#include <wx/timer.h>

class EDA_DRAW_FRAME;
class KIWAY_PLAYER;
class wxFlexGridSizer;
class wxStaticText;


/// @return the control \a aId of the (hidden) toolbars of \a aPlayer, or nullptr.
wxWindow* SolidCraftFindToolbarControl( KIWAY_PLAYER* aPlayer, int aId );

/// Let the editor update its toolbar control \a aControl (its UI update handler).
void SolidCraftUpdateControl( wxWindow* aControl );

/**
 * Select the choice \a aSelection (or the check state, for a check box) of the toolbar control
 * \a aControl and send the event the control sends when the user changes it.
 */
void SolidCraftSelectControlItem( wxWindow* aControl, int aSelection );


/**
 * Copies of the controls of the (hidden) toolbars of an editor: track width, via size, layer,
 * check boxes... (not the grid and zoom selectors, which are in the navigation bar).
 *
 * The copies follow their source (items, selection, enabled state) and a change in a copy is
 * made in the source, which then sends its usual event to the editor.  The sources are looked
 * up by id each time: KiCad may destroy and recreate toolbar controls.
 */
class CONTROL_MIRROR_PANEL : public wxPanel
{
public:
    /**
     * @param aRows number of rows of the controls (filled column by column).
     * @param aTitle group name shown below the controls (empty: none).
     */
    CONTROL_MIRROR_PANEL( wxWindow* aParent, int aRows, const wxString& aTitle );
    ~CONTROL_MIRROR_PANEL() override;

    /// Mirror the controls of \a aPlayer (nullptr: none).
    void SetPlayer( KIWAY_PLAYER* aPlayer );

    bool IsEmpty() const { return m_mirrors.empty(); }

    bool AcceptsFocus() const override { return false; }

private:
    struct MIRROR
    {
        int       id;     ///< id of the source control
        wxWindow* copy;
    };

    std::vector<wxWindow*> sources() const;
    wxWindow* findSource( int aId ) const;

    void rebuild();
    void sync();
    void onCopyEvent( wxCommandEvent& aEvent );
    void onPaint( wxPaintEvent& aEvent );

    KIWAY_PLAYER*       m_player;
    int                 m_rows;
    wxFlexGridSizer*    m_grid;
    wxStaticText*       m_title;
    std::vector<MIRROR> m_mirrors;
    wxTimer             m_timer;
    bool                m_syncing;
};


/**
 * The part of the status row of an editor page right of its status bar: the main status text
 * and the content of the editor's message panel (hidden in the single-window UI), as
 * "Name value" pairs on one line.
 */
class STATUS_INFO : public wxPanel
{
public:
    STATUS_INFO( wxWindow* aParent, EDA_DRAW_FRAME* aFrame );
    ~STATUS_INFO() override;

    bool AcceptsFocus() const override { return false; }

protected:
    wxSize DoGetBestSize() const override;

private:
    struct ENTRY
    {
        wxString name;
        wxString value;
    };

    void update();
    void onPaint( wxPaintEvent& aEvent );

    EDA_DRAW_FRAME*    m_frame;
    std::vector<ENTRY> m_entries;
    wxTimer            m_timer;
};

#endif // SOLIDCRAFT_CONTROLS_H
