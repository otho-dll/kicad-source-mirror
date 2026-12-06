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

#include <vector>
#include <wx/string.h>

class KICAD_MANAGER_FRAME;
class SHELL_BUTTON;
class wxCommandEvent;
class wxEvent;
class wxPanel;
class wxSimplebook;


/**
 * Single-window ("SolidCraft") UI hosted by the project manager frame.
 *
 * Enabled by ADVANCED_CFG::m_SolidCraftUI.  Adds a workspace bar (Home + Workspace switch)
 * on top of the manager window and a book of editor pages.  "Home" shows the original
 * project manager content; a workspace shows the content of a hosted editor frame
 * (schematic, PCB, symbol editor, footprint editor, 3D viewer), together with its menu bar.
 */
class KICAD_SHELL : public KIWAY_SHELL
{
public:
    /// Pane visibility of the manager window
    enum LAYOUT
    {
        LAYOUT_ORIGINAL,    ///< the project manager as without the single-window UI (saved)
        LAYOUT_HOME,        ///< Home: only the editor launchers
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

    /**
     * Route events of the shell window to the displayed editor frame.
     *
     * @param aEvent is an event being processed by the shell frame.
     * @param aHandled receives the result if the event was routed.
     * @return true if the event was routed to the editor (the shell must not process it).
     */
    bool RouteEvent( wxEvent& aEvent, bool& aHandled );

    /// The manager rebuilt its menu bar while an editor menu bar is displayed.
    void SetHomeMenuBarDirty() { m_homeMenuBarDirty = true; }

    /// Set the pane visibility of  aLayout without updating the AUI layout (used to save the
    /// original perspective of the manager).
    void ApplyLayout( LAYOUT aLayout );

    /// @return the layout currently displayed.
    LAYOUT CurrentLayout() const { return m_layout; }

    // KIWAY_SHELL
    wxTopLevelWindow* ShellWindow() override;
    bool              ShellCanHost( KIWAY_PLAYER* aPlayer ) const override;
    wxWindow*         ShellCreatePage( KIWAY_PLAYER* aPlayer ) override;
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
    };

    void buildWorkspaceBar();
    void showLayout( LAYOUT aLayout );
    void displayMenuBar( wxMenuBar* aMenuBar );
    void syncPlayerGeometry();
    void updateWorkspaceButton();
    void sendActivate( KIWAY_PLAYER* aPlayer, bool aActive );
    void onWorkspaceButton( wxCommandEvent& aEvent );
    void onWorkspaceMenu( wxCommandEvent& aEvent );

    HOSTED*   findHosted( const KIWAY_PLAYER* aPlayer );
    WORKSPACE workspaceOf( const KIWAY_PLAYER* aPlayer ) const;

    KICAD_MANAGER_FRAME* m_frame;
    wxPanel*             m_workspaceBar;
    SHELL_BUTTON*        m_homeButton;
    SHELL_BUTTON*        m_workspaceButton;
    wxSimplebook*        m_book;

    std::vector<HOSTED>  m_hosted;
    KIWAY_PLAYER*        m_active;            ///< player whose page is displayed; nullptr: Home
    WORKSPACE            m_lastWorkspace;

    wxMenuBar*           m_homeMenuBar;       ///< manager menu bar while an editor one is shown
    bool                 m_homeMenuBarDirty;
    wxString             m_homeTitle;
    bool                 m_historyPaneShown;  ///< visibility of the optional history pane
    bool                 m_projectTreeShown;  ///< original visibility of the project tree
    LAYOUT               m_layout;            ///< displayed layout
    bool                 m_routing;           ///< re-entrancy guard for RouteEvent()
};

#endif // KICAD_SHELL_H
