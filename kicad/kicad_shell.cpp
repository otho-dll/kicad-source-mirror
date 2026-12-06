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
#include <tools/kicad_manager_actions.h>

#include <algorithm>

#include <advanced_config.h>
#include <bitmaps.h>
#include <kiway.h>
#include <kiway_player.h>
#include <tool/tool_manager.h>

#include <wx/aui/framemanager.h>
#include <wx/control.h>
#include <wx/dcbuffer.h>
#include <wx/menu.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/renderer.h>
#include <wx/settings.h>
#include <wx/statusbr.h>
#include <wx/translation.h>


static const wxString WORKSPACE_BAR_PANE = wxS( "SolidCraftWorkspaceBar" );
static const wxString EDITOR_BOOK_PANE = wxS( "SolidCraftEditors" );

// Panes of the project manager (see KICAD_MANAGER_FRAME constructor)
static const wxString TOOLBAR_PANE = wxS( "TopMainToolbar" );
static const wxString PROJECT_TREE_PANE = wxS( "ProjectTree" );
static const wxString LAUNCHERS_PANE = wxS( "Editors" );
static const wxString HISTORY_PANE = wxS( "LocalHistory" );

// Ids of the workspace popup menu; the menu handles its own events.
static const int ID_WORKSPACE_FIRST = wxID_HIGHEST + 1;


/**
 * Flat button of the workspace bar: bitmap, label and an optional drop-down arrow.
 *
 * Drawn by hand: the native button with a bitmap doesn't size itself to its label and shows
 * the focus/default state, which we don't want here.  Sends wxEVT_BUTTON when clicked.
 */
class SHELL_BUTTON : public wxControl
{
public:
    SHELL_BUTTON( wxWindow* aParent, const wxString& aLabel, bool aDropDown ) :
            wxControl( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
            m_dropDown( aDropDown ),
            m_checked( false ),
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

    void SetLabel( const wxString& aLabel ) override
    {
        wxControl::SetLabel( aLabel );
        InvalidateBestSize();
        Refresh();
    }

    void SetBitmap( const wxBitmapBundle& aBitmap )
    {
        m_bitmap = aBitmap;
        InvalidateBestSize();
        Refresh();
    }

    void SetChecked( bool aChecked )
    {
        if( m_checked != aChecked )
        {
            m_checked = aChecked;
            Refresh();
        }
    }

    bool AcceptsFocus() const override { return false; }

protected:
    wxSize DoGetBestSize() const override
    {
        wxSize bitmap = bitmapSize();
        wxSize text = GetTextExtent( GetLabel() );
        int    width = padding() + bitmap.x + text.x + padding();

        if( bitmap.x )
            width += gap();

        if( m_dropDown )
            width += gap() + arrowWidth();

        return wxSize( width, std::max( bitmap.y, text.y ) + FromDIP( 8 ) );
    }

private:
    int padding() const { return FromDIP( 6 ); }
    int gap() const { return FromDIP( 6 ); }
    int arrowWidth() const { return FromDIP( 10 ); }

    wxSize bitmapSize() const
    {
        return m_bitmap.IsOk() ? m_bitmap.GetPreferredLogicalSizeFor( this ) : wxSize( 0, 0 );
    }

    static wxColour mix( const wxColour& aBase, const wxColour& aOther, double aRatio )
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

    void onPaint( wxPaintEvent& aEvent )
    {
        wxAutoBufferedPaintDC dc( this );
        wxRect                rect = GetClientRect();
        wxColour              bg = GetParent()->GetBackgroundColour();
        wxColour              accent = wxSystemSettings::GetColour( wxSYS_COLOUR_HIGHLIGHT );

        dc.SetBackground( wxBrush( bg ) );
        dc.Clear();

        if( m_checked || m_pressed || m_hover )
        {
            double   ratio = m_pressed ? 0.45 : m_checked ? 0.30 : 0.15;
            wxColour fill = mix( bg, accent, ratio );

            dc.SetBrush( wxBrush( fill ) );
            dc.SetPen( wxPen( m_checked ? mix( bg, accent, 0.7 ) : fill ) );
            dc.DrawRoundedRectangle( rect, FromDIP( 3 ) );
        }

        int x = padding();

        if( m_bitmap.IsOk() )
        {
            wxSize size = bitmapSize();

            dc.DrawBitmap( m_bitmap.GetBitmapFor( this ), x, ( rect.height - size.y ) / 2, true );
            x += size.x + gap();
        }

        wxSize text = GetTextExtent( GetLabel() );

        dc.SetFont( GetFont() );
        dc.SetTextForeground( IsEnabled() ? GetForegroundColour()
                                          : wxSystemSettings::GetColour( wxSYS_COLOUR_GRAYTEXT ) );
        dc.DrawText( GetLabel(), x, ( rect.height - text.y ) / 2 );

        if( m_dropDown )
        {
            wxRect arrow( rect.width - padding() - arrowWidth(), 0, arrowWidth(), rect.height );
            wxRendererNative::Get().DrawDropArrow( this, dc, arrow );
        }
    }

    wxBitmapBundle m_bitmap;
    bool           m_dropDown;
    bool           m_checked;
    bool           m_hover;
    bool           m_pressed;
};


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


KICAD_SHELL::KICAD_SHELL( KICAD_MANAGER_FRAME* aFrame ) :
        m_frame( aFrame ),
        m_workspaceBar( nullptr ),
        m_homeButton( nullptr ),
        m_workspaceButton( nullptr ),
        m_book( nullptr ),
        m_active( nullptr ),
        m_lastWorkspace( WS_SCHEMATIC ),
        m_homeMenuBar( nullptr ),
        m_homeMenuBarDirty( false ),
        m_historyPaneShown( false ),
        m_projectTreeShown( true ),
        m_layout( LAYOUT_ORIGINAL ),
        m_routing( false )
{
    buildWorkspaceBar();

    m_book = new wxSimplebook( m_frame, wxID_ANY );

    wxAuiManager& aui = m_frame->m_auimgr;
    int           barHeight = m_workspaceBar->GetBestSize().y;

    aui.AddPane( m_workspaceBar, wxAuiPaneInfo().Name( WORKSPACE_BAR_PANE ).Top().Layer( 10 )
                                         .CaptionVisible( false ).PaneBorder( false )
                                         .Gripper( false ).Floatable( false ).Movable( false )
                                         .CloseButton( false ).Resizable( false ).DockFixed()
                                         .BestSize( -1, barHeight ).MinSize( -1, barHeight ) );

    aui.AddPane( m_book, wxAuiPaneInfo().Name( EDITOR_BOOK_PANE ).CenterPane()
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
                                       hosted.player->UpdateHostedLayout( true );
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

    updateWorkspaceButton();

    m_frame->Kiway().SetShell( this );
}


KICAD_SHELL::~KICAD_SHELL()
{
    m_frame->Kiway().SetShell( nullptr );

    wxASSERT_MSG( m_hosted.empty(), wxS( "Shell destroyed while editors are still hosted" ) );

    m_active = nullptr;

    if( m_homeMenuBar )
        displayMenuBar( m_homeMenuBar );
}


bool KICAD_SHELL::IsEnabled()
{
    return ADVANCED_CFG::GetCfg().m_SolidCraftUI;
}


void KICAD_SHELL::buildWorkspaceBar()
{
    m_workspaceBar = new wxPanel( m_frame, wxID_ANY );

    wxBoxSizer* sizer = new wxBoxSizer( wxHORIZONTAL );
    int         margin = m_frame->FromDIP( 4 );

    // Highlighted while Home is displayed
    m_homeButton = new SHELL_BUTTON( m_workspaceBar, _( "Home" ), false );
    m_homeButton->SetBitmap( KiBitmapBundle( BITMAPS::icon_kicad_24 ) );
    m_homeButton->SetToolTip( _( "Show the project manager" ) );
    m_homeButton->Bind( wxEVT_BUTTON, [this]( wxCommandEvent& ) { ShowHome(); } );

    m_workspaceButton = new SHELL_BUTTON( m_workspaceBar, wxEmptyString, true );
    m_workspaceButton->SetToolTip( _( "Switch workspace" ) );
    m_workspaceButton->Bind( wxEVT_BUTTON, &KICAD_SHELL::onWorkspaceButton, this );

    // A fixed size fitting every workspace, so the bar doesn't move when switching
    wxSize maxSize;

    for( int ws = 0; ws < WS_COUNT; ++ws )
    {
        m_workspaceButton->SetLabel( workspaceName( (WORKSPACE) ws ) );
        m_workspaceButton->SetBitmap( KiBitmapBundle( workspaceIcon( (WORKSPACE) ws ) ) );
        maxSize.IncTo( m_workspaceButton->GetBestSize() );
    }

    m_workspaceButton->SetMinSize( maxSize );
    m_homeButton->SetMinSize( wxSize( -1, maxSize.y ) );

    sizer->Add( m_homeButton, 0, wxALL | wxALIGN_CENTER_VERTICAL, margin );
    sizer->Add( m_workspaceButton, 0, wxTOP | wxBOTTOM | wxRIGHT | wxALIGN_CENTER_VERTICAL,
                margin );
    sizer->AddStretchSpacer();

    m_workspaceBar->SetSizer( sizer );
    m_workspaceBar->Layout();
}


void KICAD_SHELL::updateWorkspaceButton()
{
    // On Home the button shows the last used workspace
    WORKSPACE ws = m_active ? workspaceOf( m_active ) : m_lastWorkspace;

    m_workspaceButton->SetLabel( workspaceName( ws ) );
    m_workspaceButton->SetBitmap( KiBitmapBundle( workspaceIcon( ws ) ) );
    m_homeButton->SetChecked( m_active == nullptr );

    m_workspaceBar->Layout();
}


void KICAD_SHELL::onWorkspaceButton( wxCommandEvent& aEvent )
{
    wxMenu menu;

    for( int ws = 0; ws < WS_COUNT; ++ws )
    {
        wxMenuItem* item = new wxMenuItem( &menu, ID_WORKSPACE_FIRST + ws,
                                           workspaceName( (WORKSPACE) ws ) );
        item->SetBitmap( KiBitmapBundle( workspaceIcon( (WORKSPACE) ws ) ) );
        menu.Append( item );
    }

    menu.Bind( wxEVT_MENU, &KICAD_SHELL::onWorkspaceMenu, this );

    wxPoint pos = m_workspaceButton->GetPosition();
    pos.y += m_workspaceButton->GetSize().y;
    m_workspaceBar->PopupMenu( &menu, pos );
}


void KICAD_SHELL::onWorkspaceMenu( wxCommandEvent& aEvent )
{
    int ws = aEvent.GetId() - ID_WORKSPACE_FIRST;

    if( ws >= 0 && ws < WS_COUNT )
    {
        // Run after the popup menu is gone: opening an editor may take a while
        m_frame->CallAfter( [this, ws]() { SwitchWorkspace( (WORKSPACE) ws ); } );
    }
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
    m_active = nullptr;

    showLayout( LAYOUT_HOME );

    displayMenuBar( m_homeMenuBar );
    m_homeMenuBar = nullptr;

    if( m_homeMenuBarDirty )
    {
        m_homeMenuBarDirty = false;
        m_frame->ReCreateMenuBar();
    }

    m_frame->SetTitle( m_homeTitle );
    updateWorkspaceButton();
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
    if( CurrentLayout() != LAYOUT_EDITOR && aui.GetPane( HISTORY_PANE ).IsOk() )
        m_historyPaneShown = aui.GetPane( HISTORY_PANE ).IsShown();

    show( TOOLBAR_PANE, aLayout == LAYOUT_ORIGINAL );
    show( PROJECT_TREE_PANE, aLayout == LAYOUT_ORIGINAL && m_projectTreeShown );
    show( LAUNCHERS_PANE, aLayout != LAYOUT_EDITOR );
    show( HISTORY_PANE, aLayout != LAYOUT_EDITOR && m_historyPaneShown );
    show( EDITOR_BOOK_PANE, aLayout == LAYOUT_EDITOR );
}


void KICAD_SHELL::showLayout( LAYOUT aLayout )
{
    wxAuiManager& aui = m_frame->m_auimgr;

    m_frame->Freeze();

    ApplyLayout( aLayout );
    m_layout = aLayout;

    // Editors have their own status bar on their page
    if( wxStatusBar* statusBar = m_frame->GetStatusBar() )
        statusBar->Show( aLayout != LAYOUT_EDITOR );

    aui.Update();
    m_frame->SendSizeEvent();
    m_frame->Thaw();
}


void KICAD_SHELL::displayMenuBar( wxMenuBar* aMenuBar )
{
    // wxFrame::SetMenuBar() detaches (without deleting) the displayed menu bar.
    if( m_frame->wxFrame::GetMenuBar() != aMenuBar )
        m_frame->wxFrame::SetMenuBar( aMenuBar );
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
    m_hosted.push_back( { aPlayer, page } );

    if( !m_frame->IsIconized() )
        aPlayer->SetSize( m_frame->GetRect() );

    return page;
}


void KICAD_SHELL::ShellActivatePlayer( KIWAY_PLAYER* aPlayer )
{
    HOSTED* hosted = findHosted( aPlayer );

    if( !hosted )
        return;

    if( m_active != aPlayer )
    {
        if( m_active )
        {
            sendActivate( m_active, false );
        }
        else
        {
            // Leaving Home
            m_homeTitle = m_frame->GetTitle();
            m_homeMenuBar = m_frame->wxFrame::GetMenuBar();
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


void KICAD_SHELL::ShellHidePlayer( KIWAY_PLAYER* aPlayer )
{
    if( m_active == aPlayer )
        ShowHome();
}


void KICAD_SHELL::ShellPlayerDestroyed( KIWAY_PLAYER* aPlayer, wxWindow* aPage )
{
    if( m_active == aPlayer )
    {
        // The player is being destroyed: don't send it events any more
        m_active = nullptr;
        showLayout( LAYOUT_HOME );
        displayMenuBar( m_homeMenuBar );
        m_homeMenuBar = nullptr;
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
