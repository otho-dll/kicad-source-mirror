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

#include "kicad_shell.h"
#include "kicad_manager_frame.h"
#include "modern_ui_ribbon.h"
#include "modern_ui_widgets.h"
#include "modern_ui_controls.h"
#include "modern_ui_home.h"
#include "modern_ui_menus.h"
#include "modern_ui_dock_art.h"
#include <tools/kicad_manager_actions.h>

#include <algorithm>
#include <functional>
#include <memory>

#include <advanced_config.h>
#include <bitmaps.h>
#include <eda_draw_frame.h>
#include <kiway.h>
#include <kiway_player.h>
#include <layer_ids.h>
#include <settings/color_settings.h>
#include <tool/tool_manager.h>

#include <wx/aui/framemanager.h>
#include <wx/timer.h>
#include <wx/control.h>
#include <wx/dcbuffer.h>
#include <wx/menu.h>
#include <wx/panel.h>
#include <wx/popupwin.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/renderer.h>
#include <wx/settings.h>
#include <wx/statusbr.h>
#include <wx/translation.h>


static const wxString WORKSPACE_BAR_PANE = wxS( "ModernUiWorkspaceBar" );
static const wxString EDITOR_BOOK_PANE = wxS( "ModernUiEditors" );
static const wxString HOME_PANE = wxS( "ModernUiHome" );

// Panes of the project manager (see KICAD_MANAGER_FRAME constructor)
static const wxString TOOLBAR_PANE = wxS( "TopMainToolbar" );
static const wxString PROJECT_TREE_PANE = wxS( "ProjectTree" );
static const wxString LAUNCHERS_PANE = wxS( "Editors" );
static const wxString HISTORY_PANE = wxS( "LocalHistory" );


static wxString workspaceName( KICAD_SHELL::WORKSPACE aWorkspace )
{
    switch( aWorkspace )
    {
    case KICAD_SHELL::WS_SCHEMATIC:        return _( "Schematic" );
    case KICAD_SHELL::WS_PCB:              return _( "PCB" );
    case KICAD_SHELL::WS_SYMBOL_EDITOR:    return _( "Symbol Editor" );
    case KICAD_SHELL::WS_FOOTPRINT_EDITOR: return _( "Footprint Editor" );
    case KICAD_SHELL::WS_3D_VIEWER:        return _( "3D Viewer" );
    default:                               return wxEmptyString;
    }
}


static BITMAPS workspaceIcon( KICAD_SHELL::WORKSPACE aWorkspace )
{
    switch( aWorkspace )
    {
    case KICAD_SHELL::WS_SCHEMATIC:        return BITMAPS::icon_eeschema_24;
    case KICAD_SHELL::WS_PCB:              return BITMAPS::icon_pcbnew_24;
    case KICAD_SHELL::WS_SYMBOL_EDITOR:    return BITMAPS::icon_libedit_24;
    case KICAD_SHELL::WS_FOOTPRINT_EDITOR: return BITMAPS::icon_modedit_24;
    case KICAD_SHELL::WS_3D_VIEWER:        return BITMAPS::three_d;
    default:                               return BITMAPS::icon_kicad_24;
    }
}


/// Large icon of the Workspace button
static wxBitmapBundle workspaceBitmap( KICAD_SHELL::WORKSPACE aWorkspace )
{
    switch( aWorkspace )
    {
    case KICAD_SHELL::WS_SCHEMATIC:        return KiBitmapBundle( BITMAPS::icon_eeschema_32 );
    case KICAD_SHELL::WS_PCB:              return KiBitmapBundle( BITMAPS::icon_pcbnew_32 );
    case KICAD_SHELL::WS_SYMBOL_EDITOR:    return KiBitmapBundle( BITMAPS::icon_libedit_32 );
    case KICAD_SHELL::WS_FOOTPRINT_EDITOR: return KiBitmapBundle( BITMAPS::icon_modedit_32 );
    default:                       return KiBitmapBundleDef( workspaceIcon( aWorkspace ), 32 );
    }
}


/// The panes are separated by the sashes (one gap): the same gap around them.
static void setPageMargin( wxWindow* aPage, wxWindow* aAuiArea )
{
    wxSizerItem* item = aPage->GetSizer() ? aPage->GetSizer()->GetItem( aAuiArea ) : nullptr;

    if( item )
    {
        item->SetFlag( item->GetFlag() | wxALL );
        item->SetBorder( aPage->FromDIP( MODERN_UI_DOCK_ART::GAP ) );
    }
}


KICAD_SHELL::KICAD_SHELL( KICAD_MANAGER_FRAME* aFrame ) :
        m_frame( aFrame ),
        m_workspaceBar( nullptr ),
        m_homeButton( nullptr ),
        m_workspaceButton( nullptr ),
        m_ribbon( nullptr ),
        m_quickBar( nullptr ),
        m_settings( nullptr ),
        m_home( nullptr ),
        m_barCard( nullptr ),
        m_topRow( nullptr ),
        m_menuSizer( nullptr ),
        m_colourTimer( nullptr ),
        m_book( nullptr ),
        m_active( nullptr ),
        m_lastActive( nullptr ),
        m_lastWorkspace( WS_SCHEMATIC ),
        m_homeMenuBar( nullptr ),
        m_displayedMenuBar( nullptr ),
        m_historyPaneShown( false ),
        m_projectTreeShown( true ),
        m_layout( LAYOUT_ORIGINAL ),
        m_routing( false ),
        m_closing( false ),
        m_closeFrozen( false )
{
    // The menus are shown in the bar: take the menu bar off the frame
    m_homeMenuBar = m_frame->wxFrame::GetMenuBar();

    if( m_homeMenuBar )
        m_frame->wxFrame::SetMenuBar( nullptr );

    buildWorkspaceBar();

    m_book = new wxSimplebook( m_frame, wxID_ANY );

    wxAuiManager& aui = m_frame->m_auimgr;
    int           height = barHeight();

    // The panes are separate cards with rounded corners on a darker background
    aui.SetArtProvider( new MODERN_UI_DOCK_ART() );

    aui.AddPane( m_workspaceBar, wxAuiPaneInfo().Name( WORKSPACE_BAR_PANE ).Top().Layer( 10 )
                                         .CaptionVisible( false ).PaneBorder( false )
                                         .Gripper( false ).Floatable( false ).Movable( false )
                                         .CloseButton( false ).Resizable( false ).DockFixed()
                                         .BestSize( -1, height ).MinSize( -1, height ) );

    aui.AddPane( m_book, wxAuiPaneInfo().Name( EDITOR_BOOK_PANE ).CenterPane()
                                 .PaneBorder( false ).Hide() );

    m_home = new HOME_PANEL( m_frame, m_frame );
    aui.AddPane( m_home, wxAuiPaneInfo().Name( HOME_PANE ).CenterPane()
                                 .PaneBorder( false ).Hide() );

    m_historyPaneShown = aui.GetPane( HISTORY_PANE ).IsShown();
    m_projectTreeShown = aui.GetPane( PROJECT_TREE_PANE ).IsShown();

    ApplyLayout( LAYOUT_HOME );
    m_layout = LAYOUT_HOME;
    aui.Update();

    // The hidden editor frames don't get the DPI changes of the shell
    m_frame->Bind( wxEVT_DPI_CHANGED,
                   [this]( wxDPIChangedEvent& aEvent )
                   {
                       m_frame->CallAfter(
                               [this]()
                               {
                                   for( HOSTED& hosted : m_hosted )
                                   {
                                       if( hosted.auiArea )
                                           setPageMargin( hosted.page, hosted.auiArea );

                                       hosted.player->UpdateHostedLayout( true );
                                   }
                               } );

                       aEvent.Skip();
                   } );

    m_frame->Bind( wxEVT_SIZE,
                   [this]( wxSizeEvent& aEvent )
                   {
                       syncPlayerGeometry();
                       aEvent.Skip();
                   } );

    m_frame->Bind( wxEVT_MOVE,
                   [this]( wxMoveEvent& aEvent )
                   {
                       syncPlayerGeometry();
                       aEvent.Skip();
                   } );

    displayMenuBar( m_homeMenuBar );
    updateWorkspaceButton();

    m_frame->Kiway().SetShell( this );
}


KICAD_SHELL::~KICAD_SHELL()
{
    m_frame->Kiway().SetShell( nullptr );

    if( m_colourTimer )
    {
        m_colourTimer->Stop();
        delete m_colourTimer;
    }

    wxASSERT_MSG( m_hosted.empty(), wxS( "Shell destroyed while editors are still hosted" ) );

    m_active = nullptr;
    m_displayedMenuBar = nullptr;

    // Give the menu bar back to the frame, which deletes it
    if( m_homeMenuBar )
        m_frame->wxFrame::SetMenuBar( m_homeMenuBar );
}


bool KICAD_SHELL::IsEnabled()
{
    return ADVANCED_CFG::GetCfg().m_ModernUI;
}


void KICAD_SHELL::buildWorkspaceBar()
{
    m_workspaceBar = new wxPanel( m_frame, wxID_ANY );
    m_workspaceBar->SetBackgroundColour( ModernUiBaseColour() );

    int margin = m_frame->FromDIP( 4 );
    int gap = m_frame->FromDIP( MODERN_UI_DOCK_ART::GAP );

    /*
     * Cards on the background (the canvas colour in an editor):
     *   [ Home (small)      ]  [ menus of the displayed editor, save/undo/redo           ]
     *   [ Workspace (large) ]  [ ribbon of the displayed workspace, its toolbar settings ]
     * On Home the right card has only the ribbon (no menus), vertically centered.
     */
    MODERN_UI_CARD* homeCard = new MODERN_UI_CARD( m_workspaceBar, wxEmptyString, 4 );
    MODERN_UI_CARD* workspaceCard = new MODERN_UI_CARD( m_workspaceBar, wxEmptyString, 4 );
    MODERN_UI_CARD* rightCard = new MODERN_UI_CARD( m_workspaceBar, wxEmptyString, 4 );
    m_barCard = rightCard;

    m_homeButton = new SHELL_BUTTON( homeCard, _( "Home" ), false );
    m_homeButton->SetBitmap( KiBitmapBundle( BITMAPS::icon_kicad_16 ) );
    m_homeButton->SetToolTip( _( "Show the start page and the project files" ) );
    m_homeButton->Bind( wxEVT_BUTTON, [this]( wxCommandEvent& ) { ShowHome(); } );

    m_workspaceButton = new SHELL_BUTTON( workspaceCard, wxEmptyString, true );
    m_workspaceButton->SetToolTip( _( "Switch workspace" ) );
    m_workspaceButton->Bind( wxEVT_BUTTON, &KICAD_SHELL::onWorkspaceButton, this );

    // A fixed width fitting every workspace, so the ribbon doesn't move when switching
    wxSize maxSize;

    for( int ws = 0; ws < WS_COUNT; ++ws )
    {
        m_workspaceButton->SetLabel( workspaceName( (WORKSPACE) ws ) );
        m_workspaceButton->SetBitmap( workspaceBitmap( (WORKSPACE) ws ) );
        maxSize.IncTo( m_workspaceButton->GetBestSize() );
    }

    m_workspaceButton->SetMinSize( wxSize( maxSize.x + 2 * margin, -1 ) );

    homeCard->GetContentSizer()->Add( m_homeButton, 0, wxEXPAND );
    workspaceCard->GetContentSizer()->Add( m_workspaceButton, 1, wxEXPAND );

    wxBoxSizer* leftColumn = new wxBoxSizer( wxVERTICAL );
    leftColumn->Add( homeCard, 0, wxEXPAND | wxBOTTOM, gap );
    leftColumn->Add( workspaceCard, 1, wxEXPAND );

    m_topRow = new wxBoxSizer( wxHORIZONTAL );
    m_topRow->SetMinSize( wxSize( -1, m_homeButton->GetBestSize().y ) );

    m_menuSizer = new wxBoxSizer( wxHORIZONTAL );
    m_topRow->Add( m_menuSizer, 0, wxEXPAND );

    m_quickBar = new MODERN_UI_RIBBON( rightCard, RIBBON_STYLE::COMPACT );
    m_topRow->Add( m_quickBar, 0, wxEXPAND | wxLEFT, margin );
    m_topRow->AddStretchSpacer();

    wxBoxSizer* ribbonRow = new wxBoxSizer( wxHORIZONTAL );

    m_ribbon = new MODERN_UI_RIBBON( rightCard, RIBBON_STYLE::LARGE );
    ribbonRow->Add( m_ribbon, 0, wxEXPAND );
    ribbonRow->AddStretchSpacer();

    // The toolbar settings of the editor at the right end of the card
    m_settings = new CONTROL_MIRROR_PANEL( rightCard, 2, _( "Settings" ) );
    m_settings->Hide();
    ribbonRow->Add( m_settings, 0, wxEXPAND );

    wxSizer* right = rightCard->GetContentSizer();
    right->AddStretchSpacer();
    right->Add( m_topRow, 0, wxEXPAND | wxBOTTOM, margin );
    right->Add( ribbonRow, 0, wxEXPAND );
    right->AddStretchSpacer();

    // The ribbon card takes the rest of the width.  Below the bar: the margin of the editor page
    // (see ShellPlayerHosted()), so every gap between the cards is the same.
    wxBoxSizer* sizer = new wxBoxSizer( wxHORIZONTAL );
    sizer->Add( leftColumn, 0, wxEXPAND | wxLEFT | wxTOP, gap );
    sizer->Add( rightCard, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap );

    m_workspaceBar->SetSizer( sizer );
    m_workspaceBar->Layout();

    // Follows the colours of the displayed editor (canvas background, colour theme changes).
    // Stopped and deleted by the destructor of the shell, which runs before the bar is destroyed
    // (the frame deletes the shell, then its children).
    m_colourTimer = new wxTimer( m_workspaceBar );
    m_workspaceBar->Bind( wxEVT_TIMER, [this]( wxTimerEvent& ) { updateCanvasColours(); } );
    m_colourTimer->Start( 1000 );
}


int KICAD_SHELL::barHeight() const
{
    // Constant: the height with the menu row (editors), whatever is displayed
    int margin = m_frame->FromDIP( 4 );
    int gap = m_frame->FromDIP( MODERN_UI_DOCK_ART::GAP );
    int pad = 2 * m_frame->FromDIP( 4 );
    int home = pad + m_homeButton->GetBestSize().y;
    int ribbon = std::max( m_ribbon->GetBestSize().y, m_workspaceButton->GetBestSize().y );

    if( m_settings->IsShown() )
        ribbon = std::max( ribbon, m_settings->GetBestSize().y );

    int left = home + gap + pad + m_workspaceButton->GetBestSize().y;
    int right = pad + m_homeButton->GetBestSize().y + margin + ribbon;

    // The gap below is the margin of the editor page
    return gap + std::max( left, right );
}


wxColour KICAD_SHELL::canvasColour( KIWAY_PLAYER* aPlayer ) const
{
    if( EDA_DRAW_FRAME* frame = dynamic_cast<EDA_DRAW_FRAME*>( aPlayer ) )
    {
        // The board editors don't set their draw background colour: the canvas has the
        // background colour of the board theme
        if( frame->IsType( FRAME_PCB_EDITOR ) || frame->IsType( FRAME_FOOTPRINT_EDITOR )
                || frame->IsType( FRAME_FOOTPRINT_VIEWER ) )
        {
            if( COLOR_SETTINGS* settings = frame->GetColorSettings() )
                return settings->GetColor( LAYER_PCB_BACKGROUND ).ToColour();
        }

        return frame->GetDrawBgColor().ToColour();
    }

    return ModernUiBaseColour();
}


void KICAD_SHELL::updateCanvasColours()
{
    // The canvas of each editor is a card of its background colour (colour theme changes)
    for( HOSTED& hosted : m_hosted )
    {
        wxAuiManager* aui = hosted.auiArea ? wxAuiManager::GetManager( hosted.auiArea ) : nullptr;
        auto*         art = aui ? dynamic_cast<MODERN_UI_DOCK_ART*>( aui->GetArtProvider() )
                                : nullptr;
        wxColour      colour = canvasColour( hosted.player );

        if( !art || art->GetCenterColour() == colour )
            continue;

        art->SetCenterColour( colour );
        hosted.auiArea->Refresh();
    }
}


void KICAD_SHELL::ShellPlayerHosted( KIWAY_PLAYER* aPlayer, wxWindow* aPage, wxWindow* aAuiArea )
{
    HOSTED* hosted = findHosted( aPlayer );

    if( !hosted )
        return;

    hosted->auiArea = aAuiArea;

    // The canvas and the panes are rounded cards (see KIWAY_PLAYER::applyHostedPaneLayout()) on
    // the neutral background, as the bar and the Home page.
    if( wxAuiManager* aui = wxAuiManager::GetManager( aAuiArea ) )
    {
        MODERN_UI_DOCK_ART* art = new MODERN_UI_DOCK_ART();

        art->SetCenterColour( canvasColour( aPlayer ) );
        aui->SetArtProvider( art );

        aPage->SetBackgroundColour( ModernUiBaseColour() );
        aAuiArea->SetBackgroundColour( ModernUiBaseColour() );
        setPageMargin( aPage, aAuiArea );
    }
}


EDA_BASE_FRAME* KICAD_SHELL::displayedFrame() const
{
    if( m_active )
        return m_active;

    return m_frame;
}


void KICAD_SHELL::updateWorkspaceButton()
{
    // On Home the button shows the last used workspace
    WORKSPACE ws = m_active ? workspaceOf( m_active ) : m_lastWorkspace;

    m_workspaceButton->SetLabel( workspaceName( ws ) );
    m_workspaceButton->SetBitmap( workspaceBitmap( ws ) );

    // The displayed one is highlighted
    m_homeButton->SetAccent( m_active == nullptr );
    m_workspaceButton->SetAccent( m_active != nullptr );

    FRAME_T frameType = m_active ? m_active->GetFrameType() : KICAD_MAIN_FRAME_T;

    m_ribbon->SetFrame( displayedFrame(), GetRibbonLayout( frameType ) );
    m_quickBar->SetFrame( displayedFrame(), GetQuickBarLayout( frameType ) );
    m_settings->SetPlayer( m_active );

    // Home has no menus nor quick buttons: no empty row above the ribbon
    m_barCard->GetContentSizer()->Show( m_topRow, m_active != nullptr );

    int height = barHeight();

    if( wxAuiPaneInfo& pane = m_frame->m_auimgr.GetPane( WORKSPACE_BAR_PANE );
        pane.IsOk() && pane.best_size.y != height )
    {
        pane.BestSize( -1, height ).MinSize( -1, height );
        m_frame->m_auimgr.Update();
    }

    updateCanvasColours();

    m_workspaceBar->Layout();
    m_barCard->Layout();
}


/**
 * Drop-down of the Workspace button: a button per workspace, of the size of the Workspace
 * button.
 */
class WORKSPACE_POPUP : public wxPopupTransientWindow
{
public:
    WORKSPACE_POPUP( wxWindow* aParent, const wxSize& aButtonSize, KICAD_SHELL::WORKSPACE aCurrent,
                     std::function<void( KICAD_SHELL::WORKSPACE )> aOnChoice ) :
            wxPopupTransientWindow( aParent, wxBORDER_SIMPLE )
    {
        SetBackgroundColour( ModernUiCardColour() );

        wxBoxSizer* sizer = new wxBoxSizer( wxVERTICAL );
        int         margin = FromDIP( 2 );

        for( int ws = 0; ws < KICAD_SHELL::WS_COUNT; ++ws )
        {
            KICAD_SHELL::WORKSPACE workspace = (KICAD_SHELL::WORKSPACE) ws;
            SHELL_BUTTON*          button = new SHELL_BUTTON( this, workspaceName( workspace ),
                                                              false );

            button->SetBitmap( workspaceBitmap( workspace ) );
            button->SetLeftAligned( true );
            button->SetChecked( workspace == aCurrent );
            button->SetMinSize( aButtonSize );

            button->Bind( wxEVT_BUTTON,
                          [this, workspace, aOnChoice]( wxCommandEvent& )
                          {
                              Dismiss();
                              aOnChoice( workspace );
                          } );

            sizer->Add( button, 0, wxEXPAND | wxALL, margin );
        }

        SetSizerAndFit( sizer );
    }

protected:
    void OnDismiss() override
    {
        // Deleted when idle (after the handler of the chosen button)
        Destroy();
    }
};


void KICAD_SHELL::onWorkspaceButton( wxCommandEvent& aEvent )
{
    WORKSPACE current = m_active ? workspaceOf( m_active ) : m_lastWorkspace;

    WORKSPACE_POPUP* popup = new WORKSPACE_POPUP(
            m_workspaceBar, m_workspaceButton->GetSize(), current,
            [this]( WORKSPACE aWorkspace )
            {
                // After the popup is gone: opening an editor may take a while
                m_frame->CallAfter( [this, aWorkspace]() { SwitchWorkspace( aWorkspace ); } );
            } );

    // Over the button, the current workspace first
    wxPoint pos = m_workspaceButton->GetScreenPosition();
    popup->Position( pos, wxSize( 0, 0 ) );
    popup->Popup();
}


void KICAD_SHELL::SwitchWorkspace( WORKSPACE aWorkspace )
{
    TOOL_MANAGER* toolMgr = m_frame->GetToolManager();

    switch( aWorkspace )
    {
    case WS_SCHEMATIC:        toolMgr->RunAction( KICAD_MANAGER_ACTIONS::editSchematic );  break;
    case WS_PCB:              toolMgr->RunAction( KICAD_MANAGER_ACTIONS::editPCB );        break;
    case WS_SYMBOL_EDITOR:    toolMgr->RunAction( KICAD_MANAGER_ACTIONS::editSymbols );    break;
    case WS_FOOTPRINT_EDITOR: toolMgr->RunAction( KICAD_MANAGER_ACTIONS::editFootprints ); break;

    case WS_3D_VIEWER:
    {
        // The 3D viewer belongs to the board editor
        KIWAY_PLAYER* pcb = m_frame->Kiway().Player( FRAME_PCB_EDITOR, false );

        if( !pcb || !pcb->IsShown() )
        {
            toolMgr->RunAction( KICAD_MANAGER_ACTIONS::editPCB );
            pcb = m_frame->Kiway().Player( FRAME_PCB_EDITOR, false );
        }

        // By name: TOOL_ACTION objects of the common library are per module.
        if( pcb && pcb->IsShown() && pcb->GetToolManager() )
            pcb->GetToolManager()->RunAction( "common.Control.show3DViewer" );

        break;
    }

    default:
        break;
    }
}


void KICAD_SHELL::ShowHome()
{
    if( !m_active )
        return;

    sendActivate( m_active, false );
    m_lastActive = m_active;
    m_active = nullptr;

    showLayout( LAYOUT_HOME );
    displayMenuBar( m_homeMenuBar );
    m_frame->SetTitle( m_homeTitle );
    updateWorkspaceButton();
    m_home->UpdateContent();
}


wxString KICAD_SHELL::LastEditorName() const
{
    if( !m_lastActive || !m_lastActive->IsShown() )
        return wxEmptyString;

    for( const HOSTED& hosted : m_hosted )
    {
        if( hosted.player == m_lastActive )
            return workspaceName( workspaceOf( m_lastActive ) );
    }

    return wxEmptyString;
}


void KICAD_SHELL::ShowLastEditor()
{
    if( !LastEditorName().IsEmpty() )
        ShellActivatePlayer( m_lastActive );
}


void KICAD_SHELL::ApplyLayout( LAYOUT aLayout )
{
    wxAuiManager& aui = m_frame->m_auimgr;

    auto show =
            [&]( const wxString& aName, bool aShow )
            {
                if( aui.GetPane( aName ).IsOk() )
                    aui.GetPane( aName ).Show( aShow );
            };

    // Remember the state of the optional history pane (toggled by the user) when it is shown
    if( CurrentLayout() == LAYOUT_ORIGINAL && aui.GetPane( HISTORY_PANE ).IsOk() )
        m_historyPaneShown = aui.GetPane( HISTORY_PANE ).IsShown();

    show( TOOLBAR_PANE, aLayout == LAYOUT_ORIGINAL );
    // Home is a full page with its own side menu: no bar, no panes next to it
    show( WORKSPACE_BAR_PANE, aLayout == LAYOUT_EDITOR );
    show( PROJECT_TREE_PANE, aLayout == LAYOUT_ORIGINAL && m_projectTreeShown );
    show( LAUNCHERS_PANE, aLayout == LAYOUT_ORIGINAL );
    show( HISTORY_PANE, aLayout == LAYOUT_ORIGINAL && m_historyPaneShown );
    show( EDITOR_BOOK_PANE, aLayout == LAYOUT_EDITOR );
    show( HOME_PANE, aLayout == LAYOUT_HOME );
}


void KICAD_SHELL::showLayout( LAYOUT aLayout )
{
    wxAuiManager& aui = m_frame->m_auimgr;

    m_frame->Freeze();

    ApplyLayout( aLayout );
    m_layout = aLayout;

    // Editors have their own status bar on their page; Home has none
    if( wxStatusBar* statusBar = m_frame->GetStatusBar() )
        statusBar->Show( aLayout == LAYOUT_ORIGINAL );

    aui.Update();
    m_frame->SendSizeEvent();
    m_frame->Thaw();
}


void KICAD_SHELL::displayMenuBar( wxMenuBar* aMenuBar )
{
    m_displayedMenuBar = aMenuBar;
    rebuildMenuButtons();
}


void KICAD_SHELL::SetHomeMenuBar( wxMenuBar* aMenuBar )
{
    wxMenuBar* old = m_homeMenuBar;

    m_homeMenuBar = aMenuBar;

    if( !m_active )
        displayMenuBar( m_homeMenuBar );

    delete old;

    // The recent projects are in this menu bar
    if( m_home )
        m_home->UpdateContent();
}


std::set<int> KICAD_SHELL::barCommandIds() const
{
    std::set<int> ids;

    if( !m_active )
        return ids;

    FRAME_T frameType = m_active->GetFrameType();

    for( const RIBBON_LAYOUT_DEF* layout : { GetRibbonLayout( frameType ),
                                             GetQuickBarLayout( frameType ),
                                             GetViewBarLayout( frameType ) } )
    {
        std::set<int> layoutIds = ModernUiLayoutIds( m_active, layout );
        ids.insert( layoutIds.begin(), layoutIds.end() );
    }

    return ids;
}


void KICAD_SHELL::rebuildMenuButtons()
{
    m_workspaceBar->Freeze();

    for( SHELL_BUTTON* button : m_menuButtons )
        button->Destroy();

    m_menuButtons.clear();
    m_menuButtonIndices.clear();

    // Home: every command of the manager menus is on the ribbon
    if( m_displayedMenuBar && m_active )
    {
        std::set<int> exclude = barCommandIds();

        for( size_t ii = 0; ii < m_displayedMenuBar->GetMenuCount(); ++ii )
        {
            wxMenu* menu = m_displayedMenuBar->GetMenu( ii );

            // Only what isn't on the ribbon or the other bars
            if( !ModernUiMenuHasItems( menu, exclude ) )
                continue;

            // An unattached menu bar has no native menu to take the labels from: use the title
            // stored by wxMenuBar::Append() (ACTION_MENU::GetTitle() hides it).
            wxString label = wxStripMenuCodes( menu->wxMenuBase::GetTitle() );

            if( label.IsEmpty() )
                label = m_displayedMenuBar->GetMenuLabelText( ii );

            if( label.IsEmpty() )
                continue;

            SHELL_BUTTON* button = new SHELL_BUTTON( m_barCard, label, false );
            int           index = (int) ii;

            button->Bind( wxEVT_BUTTON,
                          [this, index]( wxCommandEvent& )
                          {
                              popupMenu( index );
                          } );

            m_menuSizer->Add( button, 0, wxEXPAND );
            m_menuButtons.push_back( button );
            m_menuButtonIndices.push_back( index );
        }
    }

    m_workspaceBar->Layout();
    m_barCard->Layout();
    m_workspaceBar->Thaw();
}


void KICAD_SHELL::popupMenu( int aIndex )
{
    wxMenuBar*      menuBar = m_displayedMenuBar;
    EDA_BASE_FRAME* frame = displayedFrame();
    auto            it = std::find( m_menuButtonIndices.begin(), m_menuButtonIndices.end(), aIndex );

    if( !menuBar || it == m_menuButtonIndices.end() || aIndex >= (int) menuBar->GetMenuCount() )
        return;

    SHELL_BUTTON* button = m_menuButtons[it - m_menuButtonIndices.begin()];

    // The menu bar menus can't be popped up (they are attached to their menu bar): show a copy,
    // without the commands of the bars.
    wxMenu* copy = ModernUiCopyMenu( menuBar->GetMenu( aIndex ), frame, barCommandIds() );

    if( !copy || menuBar != m_displayedMenuBar )
    {
        delete copy;
        return;
    }

    button->SetChecked( true );

    int selected = ModernUiPopupMenu( m_barCard,
                                        wxPoint( button->GetPosition().x,
                                                 button->GetPosition().y + button->GetSize().y ),
                                        copy );

    button->SetChecked( false );

    if( selected == wxID_NONE )
        return;

    // Run it after the menu is gone (it may open a dialog, or rebuild the menu bar)
    m_frame->CallAfter(
            [this, frame, menuBar, selected]()
            {
                // The displayed editor may have changed meanwhile
                if( frame == displayedFrame() && menuBar == m_displayedMenuBar )
                    ModernUiRunMenuItem( frame, selected );
            } );
}


void KICAD_SHELL::syncPlayerGeometry()
{
    // Hidden editor frames take the geometry of the shell, so dialogs centered on them
    // appear centered on the shell.
    if( m_frame->IsIconized() )
        return;

    wxRect rect = m_frame->GetRect();

    for( HOSTED& hosted : m_hosted )
        hosted.player->SetSize( rect );
}


void KICAD_SHELL::sendActivate( KIWAY_PLAYER* aPlayer, bool aActive )
{
    wxActivateEvent event( wxEVT_ACTIVATE, aActive, aPlayer->GetId() );
    event.SetEventObject( aPlayer );
    aPlayer->GetEventHandler()->ProcessEvent( event );
}


bool KICAD_SHELL::RouteEvent( wxEvent& aEvent, bool& aHandled )
{
    if( !m_active || m_routing )
        return false;

    HOSTED* hosted = findHosted( m_active );

    if( !hosted )
        return false;

    wxEventType type = aEvent.GetEventType();
    bool        route = false;

    if( type == wxEVT_ACTIVATE )
    {
        // The shell (de)activation is the (de)activation of the displayed editor
        sendActivate( m_active, static_cast<wxActivateEvent&>( aEvent ).GetActive() );
        return false;
    }
    else if( type == wxEVT_CHAR_HOOK )
    {
        // Hotkeys of the displayed editor, not of the project manager
        route = true;
    }
    else if( type == wxEVT_MENU_OPEN || type == wxEVT_MENU_CLOSE
             || type == wxEVT_MENU_HIGHLIGHT )
    {
        // The displayed menu bar is the editor's one
        route = true;
    }
    else if( aEvent.IsCommandEvent() )
    {
        wxObject* object = aEvent.GetEventObject();

        if( wxWindow* window = wxDynamicCast( object, wxWindow ) )
            route = ( window == hosted->page ) || hosted->page->IsDescendant( window );
        else if( wxDynamicCast( object, wxMenu ) )
            route = true;   // editor menu bar; shell popup menus handle their own events
    }

    if( !route )
        return false;

    m_routing = true;
    aHandled = m_active->GetEventHandler()->ProcessEvent( aEvent );
    m_routing = false;

    return true;
}


KICAD_SHELL::HOSTED* KICAD_SHELL::findHosted( const KIWAY_PLAYER* aPlayer )
{
    for( HOSTED& hosted : m_hosted )
    {
        if( hosted.player == aPlayer )
            return &hosted;
    }

    return nullptr;
}


KICAD_SHELL::WORKSPACE KICAD_SHELL::workspaceOf( const KIWAY_PLAYER* aPlayer ) const
{
    switch( aPlayer->GetFrameType() )
    {
    case FRAME_SCH:               return WS_SCHEMATIC;
    case FRAME_PCB_EDITOR:        return WS_PCB;
    case FRAME_SCH_SYMBOL_EDITOR: return WS_SYMBOL_EDITOR;
    case FRAME_FOOTPRINT_EDITOR:  return WS_FOOTPRINT_EDITOR;
    case FRAME_PCB_DISPLAY3D:     return WS_3D_VIEWER;
    default:                      return WS_SCHEMATIC;
    }
}


wxTopLevelWindow* KICAD_SHELL::ShellWindow()
{
    return m_frame;
}


bool KICAD_SHELL::ShellCanHost( KIWAY_PLAYER* aPlayer ) const
{
    if( !aPlayer || aPlayer->IsModal() )
        return false;

    switch( aPlayer->GetFrameType() )
    {
    case FRAME_SCH:
    case FRAME_PCB_EDITOR:
    case FRAME_SCH_SYMBOL_EDITOR:
    case FRAME_FOOTPRINT_EDITOR:
        return true;

    case FRAME_PCB_DISPLAY3D:
    {
        // Only the 3D viewer of a hosted editor (not the one of a modal chooser)
        KIWAY_PLAYER* parent = dynamic_cast<KIWAY_PLAYER*>( aPlayer->GetParent() );
        return parent && parent->IsHosted();
    }

    default:
        return false;
    }
}


wxWindow* KICAD_SHELL::ShellCreatePage( KIWAY_PLAYER* aPlayer )
{
    wxPanel* page = new wxPanel( m_book, wxID_ANY );

    m_book->AddPage( page, aPlayer->GetTitle(), false );

    // The book is hidden on Home (and has no size before the first editor): give the page the
    // size of the editor area before the editor lays out its panes in it.
    wxSize pageSize = m_frame->GetClientSize();
    pageSize.y -= m_workspaceBar->GetSize().y;
    page->SetSize( pageSize.x, std::max( pageSize.y, 1 ) );
    m_hosted.push_back( { aPlayer, page, nullptr } );

    if( !m_frame->IsIconized() )
        aPlayer->SetSize( m_frame->GetRect() );

    return page;
}


wxWindow* KICAD_SHELL::ShellCreateStatusInfo( KIWAY_PLAYER* aPlayer, wxWindow* aPage )
{
    createNavigationBar( aPlayer, aPage );

    // The content of the (hidden) message panel, right of the status bar fields
    EDA_DRAW_FRAME* drawFrame = dynamic_cast<EDA_DRAW_FRAME*>( aPlayer );

    if( !drawFrame )
        return nullptr;

    STATUS_INFO* info = new STATUS_INFO( aPage, drawFrame );

    if( wxStatusBar* statusBar = drawFrame->GetStatusBar() )
        info->SetBackgroundColour( statusBar->GetBackgroundColour() );

    return info;
}


void KICAD_SHELL::createNavigationBar( KIWAY_PLAYER* aPlayer, wxWindow* aPage )
{
    const RIBBON_LAYOUT_DEF* layout = GetViewBarLayout( aPlayer->GetFrameType() );
    wxWindow*                canvas = aPlayer->GetToolCanvas();

    if( !layout || !canvas )
        return;

    // Floats over the canvas, centered at its bottom.  A child of the canvas panel, above the
    // GAL window which fills it.
    MODERN_UI_RIBBON* bar = new MODERN_UI_RIBBON( canvas, RIBBON_STYLE::DROPDOWN, 24 );
    bar->SetBackgroundColour( aPage->GetBackgroundColour() );
    bar->SetForegroundColour( aPage->GetForegroundColour() );
    bar->SetFrame( aPlayer, layout );

    auto place =
            [canvas, bar]()
            {
                wxSize size = bar->GetBestSize();
                wxSize area = canvas->GetClientSize();

                bar->SetSize( std::max( 0, ( area.x - size.x ) / 2 ),
                              std::max( 0, area.y - size.y - canvas->FromDIP( 12 ) ),
                              size.x, size.y );
                bar->Raise();
            };

    canvas->Bind( wxEVT_SIZE,
                  [place]( wxSizeEvent& aEvent )
                  {
                      place();
                      aEvent.Skip();
                  } );

    // The GAL window may be recreated (backend switch) above the bar
    bar->Bind( wxEVT_TIMER,
               [place]( wxTimerEvent& aEvent )
               {
                   place();
                   aEvent.Skip();
               } );

    place();
}


void KICAD_SHELL::ShellActivatePlayer( KIWAY_PLAYER* aPlayer )
{
    HOSTED* hosted = findHosted( aPlayer );

    if( !hosted )
        return;

    if( m_active != aPlayer )
    {
        // Closing: another editor is displayed (e.g. to ask to save it), show it
        if( m_closeFrozen )
        {
            m_closeFrozen = false;
            m_frame->Thaw();
        }

        if( m_active )
        {
            sendActivate( m_active, false );
        }
        else
        {
            // Leaving Home
            m_homeTitle = m_frame->GetTitle();
            showLayout( LAYOUT_EDITOR );
        }

        m_active = aPlayer;
        m_lastWorkspace = workspaceOf( aPlayer );

        int idx = m_book->FindPage( hosted->page );

        if( idx != wxNOT_FOUND )
            m_book->ChangeSelection( idx );

        aPlayer->UpdateHostedLayout();

        displayMenuBar( aPlayer->GetMenuBar() );
        m_frame->SetTitle( aPlayer->GetTitle() );
        updateWorkspaceButton();
        syncPlayerGeometry();
    }

    if( m_frame->IsIconized() )
        m_frame->Iconize( false );

    m_frame->Raise();
    sendActivate( aPlayer, true );

    if( wxWindow* canvas = aPlayer->GetToolCanvas() )
        canvas->SetFocus();
}


void KICAD_SHELL::BeginClose()
{
    m_closing = true;

    // Keep the displayed editor on screen while the editors are closed (Home is not shown)
    if( !m_closeFrozen && m_frame->IsShown() )
    {
        m_frame->Freeze();
        m_closeFrozen = true;
    }
}


void KICAD_SHELL::EndClose( bool aClosed )
{
    if( aClosed )
    {
        // The window is destroyed later (saving the settings takes a moment): it disappears now
        m_frame->Hide();
    }
    else if( !m_active && m_layout == LAYOUT_EDITOR )
    {
        // The displayed editor was closed before the user cancelled
        showLayout( LAYOUT_HOME );
        m_home->UpdateContent();
    }

    if( m_closeFrozen )
    {
        m_closeFrozen = false;
        m_frame->Thaw();
    }

    m_closing = aClosed;
}


void KICAD_SHELL::ShellHidePlayer( KIWAY_PLAYER* aPlayer )
{
    if( m_active != aPlayer )
        return;

    if( m_closing )
    {
        sendActivate( m_active, false );
        m_active = nullptr;
        displayMenuBar( m_homeMenuBar );
        m_frame->SetTitle( m_homeTitle );
        return;
    }

    ShowHome();
}


void KICAD_SHELL::ShellPlayerDestroyed( KIWAY_PLAYER* aPlayer, wxWindow* aPage )
{
    if( m_lastActive == aPlayer )
        m_lastActive = nullptr;

    if( m_active == aPlayer )
    {
        // The player is being destroyed: don't send it events any more
        m_active = nullptr;

        // Closing the window: Home is not shown (see BeginClose())
        if( !m_closing )
            showLayout( LAYOUT_HOME );

        displayMenuBar( m_homeMenuBar );
        m_frame->SetTitle( m_homeTitle );
        updateWorkspaceButton();
    }

    for( auto it = m_hosted.begin(); it != m_hosted.end(); ++it )
    {
        if( it->player == aPlayer )
        {
            m_hosted.erase( it );
            break;
        }
    }

    int idx = m_book->FindPage( aPage );

    if( idx != wxNOT_FOUND )
        m_book->RemovePage( idx );

    delete aPage;
}


void KICAD_SHELL::ShellMenuBarChanged( KIWAY_PLAYER* aPlayer, wxMenuBar* aOldMenuBar )
{
    if( m_active == aPlayer )
        displayMenuBar( aPlayer->GetMenuBar() );
}


void KICAD_SHELL::ShellTitleChanged( KIWAY_PLAYER* aPlayer )
{
    if( m_active == aPlayer )
        m_frame->SetTitle( aPlayer->GetTitle() );
}


bool KICAD_SHELL::ShellIsPlayerActive( const KIWAY_PLAYER* aPlayer ) const
{
    return m_active == aPlayer && m_frame->IsActive();
}
