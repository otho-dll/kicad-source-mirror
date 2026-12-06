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

#ifndef KIWAY_SHELL_H_
#define KIWAY_SHELL_H_

class KIWAY_PLAYER;
class wxMenuBar;
class wxTopLevelWindow;
class wxWindow;

/**
 * The window hosting the editors in the single-window ("SolidCraft") UI.
 *
 * When ADVANCED_CFG::m_SolidCraftUI is set, the project manager registers itself with
 * KIWAY::SetShell().  The first time a KIWAY_PLAYER is shown it asks the shell whether it
 * should be hosted.  A hosted player stays alive as a hidden top level frame (it keeps its
 * tools, actions, settings and dialogs) but its content (canvas, toolbars, panes, status bar)
 * is moved to a page of the shell window, and its menu bar is displayed by the shell.
 * Non-hosted players are owned by the shell so they get no taskbar entry of their own.
 */
class KIWAY_SHELL
{
public:
    virtual ~KIWAY_SHELL() {}

    /// The top level window of the shell.
    virtual wxTopLevelWindow* ShellWindow() = 0;

    /// @return true if \a aPlayer's content should be moved into the shell window.
    virtual bool ShellCanHost( KIWAY_PLAYER* aPlayer ) const = 0;

    /// Create the page that will receive the content of \a aPlayer.
    virtual wxWindow* ShellCreatePage( KIWAY_PLAYER* aPlayer ) = 0;

    /**
     * Create the window shown right of the status bar of \a aPage (optional).  The shell may
     * also add its own controls to the page (e.g. over the canvas).
     */
    virtual wxWindow* ShellCreateStatusInfo( KIWAY_PLAYER* aPlayer, wxWindow* aPage )
    {
        return nullptr;
    }

    /**
     * The content of \a aPlayer has been moved to \a aPage; its panes are laid out by the AUI
     * manager of \a aAuiArea (the shell may change the look of the panes).
     */
    virtual void ShellPlayerHosted( KIWAY_PLAYER* aPlayer, wxWindow* aPage, wxWindow* aAuiArea ) {}

    /// Bring the page of a hosted player to the front (the player was shown or raised).
    virtual void ShellActivatePlayer( KIWAY_PLAYER* aPlayer ) = 0;

    /// A hosted player was hidden; leave its page if it is displayed.
    virtual void ShellHidePlayer( KIWAY_PLAYER* aPlayer ) = 0;

    /// A hosted player is being destroyed; forget it and delete its page.
    virtual void ShellPlayerDestroyed( KIWAY_PLAYER* aPlayer, wxWindow* aPage ) = 0;

    /// A hosted player replaced its menu bar; \a aOldMenuBar must no longer be displayed.
    virtual void ShellMenuBarChanged( KIWAY_PLAYER* aPlayer, wxMenuBar* aOldMenuBar ) = 0;

    /// A hosted player changed its title.
    virtual void ShellTitleChanged( KIWAY_PLAYER* aPlayer ) = 0;

    /// @return true if \a aPlayer's page is displayed and the shell window is active.
    virtual bool ShellIsPlayerActive( const KIWAY_PLAYER* aPlayer ) const = 0;
};

#endif  // KIWAY_SHELL_H_
