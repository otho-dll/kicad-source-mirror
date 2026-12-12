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

#ifndef KICAD_SHELL_H
#define KICAD_SHELL_H

#include <kiway_shell.h>
#include <frame_type.h>

#include <set>
#include <vector>
#include <wx/event.h>
#include <wx/colour.h>
#include <wx/string.h>

class CONTROL_MIRROR_PANEL;
class EDA_BASE_FRAME;
class HOME_PANEL;
class KICAD_MANAGER_FRAME;
class SHELL_BUTTON;
class SOLIDCRAFT_CARD;
class SOLIDCRAFT_RIBBON;
class wxCommandEvent;
class wxBoxSizer;
class wxEvent;
class wxMenu;
class wxMenuBar;
class wxPanel;
class wxSimplebook;
class wxTimer;


/**
 * Single-window ("SolidCraft") UI hosted by the project manager frame.
 *
 * Enabled by ADVANCED_CFG::m_SolidCraftUI.  Adds a workspace bar (Home + Workspace switch)
 * on top of the manager window and a book of editor pages.  "Home" shows the original
 * project manager content; a workspace shows the content of a hosted editor frame
 * (schematic, PCB, symbol editor, footprint editor, 3D viewer).
 *
 * No native menu bar is displayed: the menus of the displayed frame are buttons of the top row
 * of the bar, which pop up copies of them (see popupMenu()).
 */
class KICAD_SHELL : public KIWAY_SHELL
{
public:
    /// Pane visibility of the manager window
    enum LAYOUT
    {
        LAYOUT_ORIGINAL,    ///< the project manager as without the single-window UI (saved)
        LAYOUT_HOME,        ///< Home: the shell bar only
        LAYOUT_EDITOR       ///< an editor page
    };

    enum WORKSPACE
    {
        WS_SCHEMATIC = 0,
        WS_PCB,
        WS_SYMBOL_EDITOR,
        WS_FOOTPRINT_EDITOR,
        WS_3D_VIEWER,
        WS_COUNT
    };

    KICAD_SHELL( KICAD_MANAGER_FRAME* aFrame );
    ~KICAD_SHELL() override;

    /// @return true if the single-window UI is enabled in the advanced config.
    static bool IsEnabled();

    /// Show the project manager content (Home).
    void ShowHome();

    /// Open (if needed) and show the editor of \a aWorkspace.
    void SwitchWorkspace( WORKSPACE aWorkspace );

    /// @return true if an editor page is displayed (otherwise Home is).
    bool IsEditorMode() const { return m_active != nullptr; }

    /// @return the name of the editor displayed before Home (empty: none is open).
    wxString LastEditorName() const;

    /// Display the editor displayed before Home again (Home: "Back to ...").
    void ShowLastEditor();

    /**
     * Route events of the shell window to the displayed editor frame.
     *
     * @param aEvent is an event being processed by the shell frame.
     * @param aHandled receives the result if the event was routed.
     * @return true if the event was routed to the editor (the shell must not process it).
     */
    bool RouteEvent( wxEvent& aEvent, bool& aHandled );

    /// Take the (new) menu bar of the project manager; the previous one is deleted.
    void SetHomeMenuBar( wxMenuBar* aMenuBar );

    /// @return the menu bar of the project manager (owned by the shell, not attached).
    wxMenuBar* GetHomeMenuBar() const { return m_homeMenuBar; }

    /// Set the pane visibility of \a aLayout without updating the AUI layout (used to save the
    /// original perspective of the manager).
    void ApplyLayout( LAYOUT aLayout );

    /// @return the layout currently displayed.
    LAYOUT CurrentLayout() const { return m_layout; }

    /**
     * The manager window is closing: the editors are about to be closed (and may ask to save).
     *
     * Until EndClose(), closing editors don't switch the window to Home (it would be shown
     * for a moment before the window disappears).
     */
    void BeginClose();

    /**
     * End of the closing started by BeginClose().
     *
     * @param aClosed true: the window will be destroyed (it is hidden now); false: the user
     *                cancelled, Home is displayed if the displayed editor was closed.
     */
    void EndClose( bool aClosed );

    // KIWAY_SHELL
    wxTopLevelWindow* ShellWindow() override;
    bool              ShellCanHost( KIWAY_PLAYER* aPlayer ) const override;
    wxWindow*         ShellCreatePage( KIWAY_PLAYER* aPlayer ) override;
    wxWindow*         ShellCreateStatusInfo( KIWAY_PLAYER* aPlayer, wxWindow* aPage ) override;
    void              ShellPlayerHosted( KIWAY_PLAYER* aPlayer, wxWindow* aPage,
                                         wxWindow* aAuiArea ) override;
    void              ShellActivatePlayer( KIWAY_PLAYER* aPlayer ) override;
    void              ShellHidePlayer( KIWAY_PLAYER* aPlayer ) override;
    void              ShellPlayerDestroyed( KIWAY_PLAYER* aPlayer, wxWindow* aPage ) override;
    void              ShellMenuBarChanged( KIWAY_PLAYER* aPlayer, wxMenuBar* aOldMenuBar ) override;
    void              ShellTitleChanged( KIWAY_PLAYER* aPlayer ) override;
    bool              ShellIsPlayerActive( const KIWAY_PLAYER* aPlayer ) const override;

private:
    struct HOSTED
    {
        KIWAY_PLAYER* player;
        wxWindow*     page;
        wxWindow*     auiArea;   ///< window of the AUI manager of the player (in the page)
    };

    void buildWorkspaceBar();

    /// @return the (constant) height of the workspace bar.
    int barHeight() const;

    /// @return the background colour of the canvas of \a aPlayer (the colour around its cards).
    wxColour canvasColour( KIWAY_PLAYER* aPlayer ) const;

    /// Give the background of the bar and of the editor pages the colour of their canvas.
    void updateCanvasColours();
    void showLayout( LAYOUT aLayout );
    void displayMenuBar( wxMenuBar* aMenuBar );
    void syncPlayerGeometry();
    void updateWorkspaceButton();
    void sendActivate( KIWAY_PLAYER* aPlayer, bool aActive );
    void onWorkspaceButton( wxCommandEvent& aEvent );

    /// @return the frame whose menus and actions the bar shows (an editor, or the manager).
    EDA_BASE_FRAME* displayedFrame() const;

    /// @return the ids of the commands of the ribbon, the quick buttons and the navigation bar
    ///         of the displayed editor (left out of its menus).
    std::set<int> barCommandIds() const;

    /// Create the buttons of the menus of the displayed menu bar (none on Home: all of its
    /// commands are on the ribbon).
    void rebuildMenuButtons();

    /// Pop up a copy of the menu \a aIndex of the displayed menu bar below its button.
    void popupMenu( int aIndex );

    /// Add the navigation bar of \a aPlayer over its canvas.
    void createNavigationBar( KIWAY_PLAYER* aPlayer, wxWindow* aPage );

    HOSTED*   findHosted( const KIWAY_PLAYER* aPlayer );
    WORKSPACE workspaceOf( const KIWAY_PLAYER* aPlayer ) const;

    KICAD_MANAGER_FRAME* m_frame;
    wxPanel*             m_workspaceBar;
    SHELL_BUTTON*        m_homeButton;
    SHELL_BUTTON*        m_workspaceButton;
    SOLIDCRAFT_RIBBON*   m_ribbon;
    SOLIDCRAFT_RIBBON*   m_quickBar;          ///< save, undo, redo
    CONTROL_MIRROR_PANEL* m_settings;         ///< toolbar controls of the editor (ribbon group)
    HOME_PANEL*          m_home;
    SOLIDCRAFT_CARD*     m_barCard;           ///< card of the menus, quick buttons and ribbon
    wxBoxSizer*          m_topRow;            ///< menus and quick buttons (hidden on Home)
    wxBoxSizer*          m_menuSizer;
    wxTimer*             m_colourTimer;       ///< follows the canvas colours
    std::vector<int>     m_menuButtonIndices;  ///< menu bar index of each menu button
    std::vector<SHELL_BUTTON*> m_menuButtons;
    wxSimplebook*        m_book;

    std::vector<HOSTED>  m_hosted;
    KIWAY_PLAYER*        m_active;            ///< player whose page is displayed; nullptr: Home
    KIWAY_PLAYER*        m_lastActive;        ///< player displayed before Home (hosted)
    WORKSPACE            m_lastWorkspace;

    wxMenuBar*           m_homeMenuBar;       ///< manager menu bar (owned, never attached)
    wxMenuBar*           m_displayedMenuBar;  ///< menus shown in the bar
    wxString             m_homeTitle;
    bool                 m_historyPaneShown;  ///< visibility of the optional history pane
    bool                 m_projectTreeShown;  ///< original visibility of the project tree
    LAYOUT               m_layout;            ///< displayed layout
    bool                 m_routing;           ///< re-entrancy guard for RouteEvent()
    bool                 m_closing;           ///< between BeginClose() and EndClose()
    bool                 m_closeFrozen;       ///< the window was frozen by BeginClose()
};

#endif // KICAD_SHELL_H
