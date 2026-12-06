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

/**
 * @file kiway_player_host.cpp
 * Single-window UI: hosting the content of a KIWAY_PLAYER in the shell window.
 * See kiway_shell.h.
 */

#include <kiway_player.h>
#include <kiway.h>
#include <kiway_shell.h>
#include <kiplatform/ui.h>
#include <tool/action_toolbar.h>

#include <wx/menu.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/statusbr.h>
#include <wx/weakref.h>


// Changes of the panes of a hosted frame (m_hostedPaneChanges) other than a dock direction
static const int HOSTED_CHANGE_HIDDEN = -1;   ///< the pane was shown
static const int HOSTED_CHANGE_BORDER = -2;   ///< the pane had no border


bool KIWAY_PLAYER::Show( bool aShow )
{
    if( aShow && !m_shellChecked )
    {
        m_shellChecked = true;

        if( KIWAY_SHELL* shell = HasKiway() ? Kiway().GetShell() : nullptr )
        {
            if( shell->ShellCanHost( this ) )
                hostInShell( shell );
            else if( shell->ShellWindow() != this )
                KIPLATFORM::UI::SetTaskbarOwner( this, shell->ShellWindow() );
        }
    }

    if( !IsHosted() )
        return EDA_BASE_FRAME::Show( aShow );

    if( aShow == m_hostedShown )
        return false;

    m_hostedShown = aShow;

    if( aShow )
        m_shell->ShellActivatePlayer( this );
    else
        m_shell->ShellHidePlayer( this );

    return true;
}


void KIWAY_PLAYER::Raise()
{
    if( !IsHosted() )
    {
        EDA_BASE_FRAME::Raise();
        return;
    }

    if( m_hostedShown )
        m_shell->ShellActivatePlayer( this );
}


bool KIWAY_PLAYER::IsShown() const
{
    if( IsHosted() )
        return m_hostedShown;

    return EDA_BASE_FRAME::IsShown();
}


bool KIWAY_PLAYER::IsShownOnScreen() const
{
    if( IsHosted() )
        return m_hostedShown && m_hostPage->IsShownOnScreen();

    return EDA_BASE_FRAME::IsShownOnScreen();
}


bool KIWAY_PLAYER::IsActive()
{
    if( IsHosted() )
        return m_shell->ShellIsPlayerActive( this );

    return EDA_BASE_FRAME::IsActive();
}


bool KIWAY_PLAYER::Enable( bool aEnable )
{
    bool changed = EDA_BASE_FRAME::Enable( aEnable );

    // Code disabling this frame (modal frames, quasi-modal dialogs) means "block the user
    // from this editor": block the window that actually shows it.
    if( IsHosted() )
        m_shell->ShellWindow()->Enable( aEnable );

    return changed;
}


void KIWAY_PLAYER::Iconize( bool aIconize )
{
    if( !IsHosted() )
    {
        EDA_BASE_FRAME::Iconize( aIconize );
        return;
    }

    // Only restoring is forwarded; a hosted editor never minimizes the whole shell.
    if( !aIconize && m_shell->ShellWindow()->IsIconized() )
        m_shell->ShellWindow()->Iconize( false );
}


bool KIWAY_PLAYER::IsIconized() const
{
    if( IsHosted() )
        return m_shell->ShellWindow()->IsIconized();

    return EDA_BASE_FRAME::IsIconized();
}


void KIWAY_PLAYER::Maximize( bool aMaximize )
{
    // A hosted frame takes the geometry of the shell; maximizing the hidden frame would show it.
    if( !IsHosted() )
        EDA_BASE_FRAME::Maximize( aMaximize );
}


void KIWAY_PLAYER::Restore()
{
    if( !IsHosted() )
        EDA_BASE_FRAME::Restore();
}


void KIWAY_PLAYER::SetTitle( const wxString& aTitle )
{
    EDA_BASE_FRAME::SetTitle( aTitle );

    if( IsHosted() )
        m_shell->ShellTitleChanged( this );
}


void KIWAY_PLAYER::SetMenuBar( wxMenuBar* aMenuBar )
{
    if( !IsHosted() )
    {
        EDA_BASE_FRAME::SetMenuBar( aMenuBar );
        return;
    }

    // The menu bar of a hosted frame is displayed by the shell.  Callers delete the previous
    // menu bar (obtained from GetMenuBar()) right after this call, so the shell must stop
    // displaying it now.
    wxMenuBar* oldMenuBar = m_hostedMenuBar;
    m_hostedMenuBar = aMenuBar;
    m_shell->ShellMenuBarChanged( this, oldMenuBar );
}


wxMenuBar* KIWAY_PLAYER::GetMenuBar() const
{
    if( IsHosted() )
        return m_hostedMenuBar;

    return EDA_BASE_FRAME::GetMenuBar();
}


void KIWAY_PLAYER::SetFocus()
{
    if( !IsHosted() )
    {
        EDA_BASE_FRAME::SetFocus();
        return;
    }

    // Focusing the hidden frame would activate it (and deactivate the shell): focus the
    // displayed content instead.
    if( wxWindow* canvas = GetToolCanvas() )
        canvas->SetFocus();
    else
        m_hostPage->SetFocus();
}


void KIWAY_PLAYER::applyHostedPaneLayout( bool aHosted )
{
    if( !aHosted )
    {
        for( const auto& [name, direction] : m_hostedPaneChanges )
        {
            wxAuiPaneInfo& pane = m_auimgr.GetPane( name );

            if( !pane.IsOk() )
                continue;

            if( direction == HOSTED_CHANGE_HIDDEN )
                pane.Show();
            else if( direction == HOSTED_CHANGE_BORDER )
                pane.PaneBorder( false );
            else
                pane.Direction( direction );
        }

        m_hostedPaneChanges.clear();
        return;
    }

    // Recorded changes: a direction (>= 0) or one of the HOSTED_CHANGE_ codes
    auto changed =
            [&]( const wxString& aName, int aChange )
            {
                for( const auto& change : m_hostedPaneChanges )
                {
                    if( change.first == aName
                        && ( aChange < 0 ? change.second == aChange : change.second >= 0 ) )
                    {
                        return true;
                    }
                }

                return false;
            };

    wxAuiPaneInfoArray& panes = m_auimgr.GetAllPanes();

    for( size_t ii = 0; ii < panes.GetCount(); ii++ )
    {
        wxAuiPaneInfo& pane = panes.Item( ii );

        if( !pane.window || pane.IsFloating() || pane.name.IsEmpty() )
            continue;

        if( pane.IsToolbar() )
        {
            if( pane.IsShown() )
            {
                // The ribbon and the navigation bar of the shell replace the toolbars; their controls
                // (track width, via, layer, grid, zoom...) are mirrored there.
                if( !changed( pane.name, HOSTED_CHANGE_HIDDEN ) )
                    m_hostedPaneChanges.emplace_back( pane.name, HOSTED_CHANGE_HIDDEN );

                pane.Hide();
            }
        }
        else if( pane.name == wxS( "MsgPanel" ) )
        {
            // Its content is shown in the status row
            if( pane.IsShown() )
            {
                if( !changed( pane.name, HOSTED_CHANGE_HIDDEN ) )
                    m_hostedPaneChanges.emplace_back( pane.name, HOSTED_CHANGE_HIDDEN );

                pane.Hide();
            }
        }
        else
        {
            // Panels on the right side
            if( pane.dock_direction == wxAUI_DOCK_LEFT )
            {
                if( !changed( pane.name, 0 ) )
                    m_hostedPaneChanges.emplace_back( pane.name, pane.dock_direction );

                pane.Direction( wxAUI_DOCK_RIGHT );
            }

            // Each panel and the canvas is a card of the shell's dock art (drawn in its border)
            if( !pane.HasBorder() )
            {
                if( !changed( pane.name, HOSTED_CHANGE_BORDER ) )
                    m_hostedPaneChanges.emplace_back( pane.name, HOSTED_CHANGE_BORDER );

                pane.PaneBorder( true );
            }
        }
    }
}


std::vector<wxWindow*> KIWAY_PLAYER::GetToolbarControls() const
{
    std::vector<wxWindow*> controls;

    for( ACTION_TOOLBAR* toolbar : { m_tbTopMain, m_tbTopAux, m_tbLeft, m_tbRight } )
    {
        if( !toolbar )
            continue;

        for( size_t ii = 0; ii < toolbar->GetToolCount(); ++ii )
        {
            wxAuiToolBarItem* item = toolbar->FindToolByIndex( (int) ii );

            if( item && item->GetWindow() )
                controls.push_back( item->GetWindow() );
        }
    }

    return controls;
}


void KIWAY_PLAYER::prepareAuiLayoutSave( bool aBeforeSave )
{
    // Save the frame's own layout, not the one of the single-window UI
    if( IsHosted() )
        applyHostedPaneLayout( !aBeforeSave );
}


void KIWAY_PLAYER::UpdateHostedLayout( bool aDpiChanged )
{
    if( !IsHosted() )
        return;

    // KiCad may have shown its toolbars again (e.g. after a toolbar settings change)
    applyHostedPaneLayout( true );

    wxAuiPaneInfoArray& panes = m_auimgr.GetAllPanes();

    for( size_t ii = 0; ii < panes.GetCount(); ii++ )
    {
        wxAuiPaneInfo& pinfo = panes.Item( ii );

        // Toolbars, message panel, info bars
        if( !pinfo.HasFlag( wxAuiPaneInfo::optionDockFixed ) || !pinfo.window )
            continue;

        if( aDpiChanged )
        {
            // As the frame's own DPI workaround (EDA_BASE_FRAME constructor)
            pinfo.best_size = pinfo.window->GetSize();
            pinfo.best_size.IncTo( pinfo.window->GetBestSize() );
        }

        // wxAUI keeps the size of a dock once computed (also from a saved perspective) and only
        // grows it to the minimum size of its panes: give these panes their best thickness as
        // minimum, so a dock computed before the page was laid out doesn't clip them.
        if( pinfo.dock_direction == wxAUI_DOCK_TOP || pinfo.dock_direction == wxAUI_DOCK_BOTTOM )
        {
            if( pinfo.best_size.y > 0 )
                pinfo.min_size.y = pinfo.best_size.y;
        }
        else if( pinfo.best_size.x > 0 )
        {
            pinfo.min_size.x = pinfo.best_size.x;
        }
    }

    m_hostPage->Layout();
    m_auimgr.Update();
}


void KIWAY_PLAYER::PositionStatusBar()
{
    // The status bar of a hosted frame is laid out by the shell page.
    if( !IsHosted() )
        EDA_BASE_FRAME::PositionStatusBar();
}


void KIWAY_PLAYER::hostInShell( KIWAY_SHELL* aShell )
{
    wxCHECK( aShell && !IsHosted(), /* void */ );

    wxWindow* page = aShell->ShellCreatePage( this );

    wxCHECK( page, /* void */ );

    // The panes (toolbars, canvas, panels) are laid out by the AUI manager in this area, the
    // status bar goes below it.
    wxPanel*     auiArea = new wxPanel( page, wxID_ANY );
    wxStatusBar* statusBar = EDA_BASE_FRAME::GetStatusBar();

    // Move every child window to the page.  Top level children (dialogs, popups, floating
    // panes) stay owned by this frame.
    wxWindowList children = GetChildren();

    for( wxWindow* child : children )
    {
        if( child->IsTopLevel() )
            continue;

        child->Reparent( child == statusBar ? page : auiArea );
    }

    m_auimgr.UnInit();
    m_auimgr.SetManagedWindow( auiArea );

    wxBoxSizer* sizer = new wxBoxSizer( wxVERTICAL );
    sizer->Add( auiArea, 1, wxEXPAND );

    // Status row: the status bar and the shell's status information
    wxBoxSizer* statusRow = new wxBoxSizer( wxHORIZONTAL );

    if( statusBar )
        statusRow->Add( statusBar, 1, wxEXPAND );

    if( wxWindow* info = aShell->ShellCreateStatusInfo( this, page ) )
        statusRow->Add( info, 0, wxEXPAND );

    sizer->Add( statusRow, 0, wxEXPAND );

    page->SetSizer( sizer );

    // The shell displays the menu bar of the active editor.
    m_hostedMenuBar = EDA_BASE_FRAME::GetMenuBar();

    // SetMenuBar( nullptr ) also removes the native menu from the hidden window (Windows
    // destroys the menu of a window when the window is destroyed).
    if( m_hostedMenuBar )
        EDA_BASE_FRAME::SetMenuBar( nullptr );

    // The hidden frame still owns the dialogs; keep it (and them) above the shell and off
    // the taskbar.
    KIPLATFORM::UI::SetTaskbarOwner( this, aShell->ShellWindow() );

    m_shell = aShell;
    m_hostPage = page;

    // The hidden frame only gets the DPI change of the monitor it is positioned on; the shell
    // forwards its own DPI changes (see UpdateHostedLayout()).  The frame's handlers resize
    // panes and the message panel that now live in the page, so don't run them.
    Bind( wxEVT_DPI_CHANGED,
          [this]( wxDPIChangedEvent& aEvent )
          {
              if( !IsHosted() )
                  aEvent.Skip();
          } );

    // Windows activates the (hidden) owner of a closed dialog: give the activation back to
    // the shell.
    Bind( wxEVT_ACTIVATE,
          [this]( wxActivateEvent& aEvent )
          {
              if( IsHosted() && aEvent.GetActive() && wxGetActiveWindow() == this )
              {
                  CallAfter(
                          [this]()
                          {
                              if( IsHosted() && wxGetActiveWindow() == this )
                                  m_shell->ShellWindow()->Raise();
                          } );
              }

              aEvent.Skip();
          } );

    // wxFrame forgets its status bar when the bar is reparented (RemoveChild()); keep using it
    // (status texts, field widths).  Set directly: SetStatusBar() would lay out this (emptied)
    // frame.  PositionStatusBar() leaves the bar to the page.
    if( statusBar && !EDA_BASE_FRAME::GetStatusBar() )
        m_frameStatusBar = statusBar;

    // The status bar belongs to the page: don't keep a dangling pointer if the page goes first
    if( statusBar )
    {
        // Weak: the page (and the bar) may also be deleted after this frame
        wxWeakRef<KIWAY_PLAYER> player( this );

        statusBar->Bind( wxEVT_DESTROY,
                         [player, statusBar]( wxWindowDestroyEvent& aEvent )
                         {
                             if( player && aEvent.GetEventObject() == statusBar
                                 && player->m_frameStatusBar == statusBar )
                             {
                                 player->m_frameStatusBar = nullptr;
                             }

                             aEvent.Skip();
                         } );
    }

    aShell->ShellPlayerHosted( this, page, auiArea );

    onHostedChanged();
    UpdateHostedLayout();
}


void KIWAY_PLAYER::releaseFromShell()
{
    if( !IsHosted() )
        return;

    KIWAY_SHELL* shell = m_shell;
    wxWindow*    page = m_hostPage;

    // From now on behave as a plain (hidden) frame.
    m_hostPage = nullptr;
    m_shell = nullptr;
    m_hostedShown = false;

    m_auimgr.UnInit();

    // The status bar lives in the page and is deleted with it.  Not SetStatusBar( nullptr ): it
    // lays out this frame, whose sizer may refer to windows already deleted.
    m_frameStatusBar = nullptr;

    shell->ShellPlayerDestroyed( this, page );

    delete m_hostedMenuBar;
    m_hostedMenuBar = nullptr;
}
