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

#include "solidcraft_ribbon.h"
#include "solidcraft_controls.h"
#include "solidcraft_menus.h"
#include "solidcraft_widgets.h"

#include <bitmaps.h>
#include <eda_base_frame.h>
#include <kiway_player.h>
#include <tool/action_manager.h>
#include <tool/tool_action.h>
#include <tool/tool_event.h>
#include <tool/tool_manager.h>

#include <algorithm>

#include <wx/ctrlsub.h>
#include <wx/dcbuffer.h>
#include <wx/menu.h>
#include <wx/renderer.h>
#include <wx/settings.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif


// Ids of the choices of a toolbar control in a group menu (below the action UI ids, above
// the KiCad command ids)
static const int ID_CONTROL_ITEM_FIRST = 16000;
static const int ID_CONTROL_ITEM_LAST = 16999;

// Margin above and below the buttons of the navigation bar (rounded corners), in DIP
static const int DROPDOWN_INSET = 3;

// State refresh period of the buttons (as toolbars, from the UI update handlers of the frame)
static const int UPDATE_PERIOD_MS = 200;


SOLIDCRAFT_RIBBON::SOLIDCRAFT_RIBBON( wxWindow* aParent, RIBBON_STYLE aStyle, int aIconSize ) :
        wxPanel( aParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE ),
        m_style( aStyle ),
        m_iconSize( aIconSize > 0 ? aIconSize : aStyle == RIBBON_STYLE::LARGE ? 32 : 16 ),
        m_frame( nullptr ),
        m_timer( this ),
        m_hover( nullptr ),
        m_pressed( nullptr )
{
    SetBackgroundStyle( wxBG_STYLE_PAINT );

    Bind( wxEVT_PAINT, &SOLIDCRAFT_RIBBON::onPaint, this );
    Bind( wxEVT_MOTION, &SOLIDCRAFT_RIBBON::onMouse, this );
    Bind( wxEVT_LEFT_DOWN, &SOLIDCRAFT_RIBBON::onMouse, this );
    Bind( wxEVT_LEFT_DCLICK, &SOLIDCRAFT_RIBBON::onMouse, this );
    Bind( wxEVT_LEFT_UP, &SOLIDCRAFT_RIBBON::onMouse, this );
    Bind( wxEVT_LEAVE_WINDOW, &SOLIDCRAFT_RIBBON::onMouse, this );
    Bind( wxEVT_TIMER, &SOLIDCRAFT_RIBBON::onTimer, this );
    Bind( wxEVT_SIZE,
          [this]( wxSizeEvent& aEvent )
          {
              layoutItems();

              if( m_style == RIBBON_STYLE::DROPDOWN )
                  updateShape();

              Refresh();
              aEvent.Skip();
          } );
}


void SOLIDCRAFT_RIBBON::updateShape()
{
#ifdef __WXMSW__
    // Rounded corners showing the canvas below: clip the (child) window to a rounded rectangle
    wxSize size = GetClientSize();
    int    diameter = 2 * dropDownRadius();

    if( size.x <= 0 || size.y <= 0 )
        return;

    HRGN region = ::CreateRoundRectRgn( 0, 0, size.x + 1, size.y + 1, diameter, diameter );

    // The window owns the region now
    if( region && !::SetWindowRgn( GetHWND(), region, TRUE ) )
        ::DeleteObject( region );
#endif
}


SOLIDCRAFT_RIBBON::~SOLIDCRAFT_RIBBON()
{
    m_timer.Stop();
}


void SOLIDCRAFT_RIBBON::SetFrame( EDA_BASE_FRAME* aFrame, const RIBBON_LAYOUT_DEF* aLayout )
{
    m_frame = aFrame;
    m_groups.clear();
    m_hover = nullptr;
    m_pressed = nullptr;

    ACTION_MANAGER* actionMgr = nullptr;

    if( aFrame && aFrame->GetToolManager() )
        actionMgr = aFrame->GetToolManager()->GetActionManager();

    if( actionMgr && aLayout )
    {
        // Actions unknown to the frame (other version, optional features) are left out
        for( const RIBBON_GROUP_DEF& groupDef : *aLayout )
        {
            GROUP group;
            group.name = groupDef.name;
            group.menuItems = groupDef.menuItems;
            group.controlId = groupDef.controlId;
            group.showChecked = groupDef.showChecked;

            for( const RIBBON_ITEM_DEF& itemDef : groupDef.items )
            {
                TOOL_ACTION* action = actionMgr->FindAction( itemDef.action );

                if( !action )
                    continue;

                ITEM item;
                item.action = action;
                item.caption = itemDef.caption.IsEmpty() ? action->GetFriendlyName()
                                                         : itemDef.caption;

                if( action->GetIcon() != BITMAPS::INVALID_BITMAP )
                {
                    item.bitmap = KiBitmapBundleDef( action->GetIcon(), iconSize() );
                    item.disabledBitmap = KiDisabledBitmapBundleDef( action->GetIcon(), iconSize() );
                }

                group.items.push_back( item );
            }

            for( const std::string& name : groupDef.more )
            {
                if( TOOL_ACTION* action = actionMgr->FindAction( name ) )
                    group.more.push_back( action );
            }

            // A dropdown button shows the icon of one of its actions
            if( m_style == RIBBON_STYLE::DROPDOWN && group.items.empty() )
                continue;

            if( !group.items.empty() || !group.more.empty() || !group.menuItems.empty() )
                m_groups.push_back( group );
        }
    }

    InvalidateBestSize();
    layoutItems();
    updateStates();
    Refresh();

    if( m_frame && !m_groups.empty() )
        m_timer.Start( UPDATE_PERIOD_MS );
    else
        m_timer.Stop();
}


int SOLIDCRAFT_RIBBON::labelHeight() const
{
    return GetCharHeight() + FromDIP( 4 );
}


int SOLIDCRAFT_RIBBON::itemWidth( const ITEM& aItem ) const
{
    if( m_style != RIBBON_STYLE::LARGE )
        return FromDIP( iconSize() + 10 );

    return std::max( FromDIP( iconSize() + 12 ), GetTextExtent( aItem.caption ).x + FromDIP( 10 ) );
}


int SOLIDCRAFT_RIBBON::groupWidth( const GROUP& aGroup ) const
{
    if( m_style == RIBBON_STYLE::DROPDOWN )
        return FromDIP( iconSize() + 10 ) + ( aGroup.HasDropDown() ? FromDIP( 10 ) : 0 );

    int width = 0;

    for( const ITEM& item : aGroup.items )
        width += itemWidth( item );

    if( m_style == RIBBON_STYLE::LARGE )
        width = std::max( width, GetTextExtent( aGroup.name ).x + FromDIP( 24 ) );

    return width;
}


/// Space between groups (with a separator line, except in the dropdown style)
static int groupGap( const wxWindow* aWindow, RIBBON_STYLE aStyle )
{
    return aWindow->FromDIP( aStyle == RIBBON_STYLE::DROPDOWN ? 2 : 9 );
}


wxSize SOLIDCRAFT_RIBBON::DoGetBestSize() const
{
    // As wide as the content (the compact styles center their row when given more room)
    int width = FromDIP( 8 );

    for( const GROUP& group : m_groups )
        width += groupWidth( group ) + groupGap( this, m_style );

    // Room for the rounded corners of the navigation bar
    if( m_style == RIBBON_STYLE::DROPDOWN )
        return wxSize( width + FromDIP( 8 ), FromDIP( iconSize() + 10 + 2 * DROPDOWN_INSET ) );

    if( m_style != RIBBON_STYLE::LARGE )
        return wxSize( width, FromDIP( iconSize() + 10 ) );

    // icon, caption, group name (independent of the content: the bar keeps its height)
    int height = FromDIP( 4 + iconSize() + 4 ) + GetCharHeight() + FromDIP( 4 ) + labelHeight();

    return wxSize( width, height );
}


void SOLIDCRAFT_RIBBON::layoutItems()
{
    int x = FromDIP( 4 );
    int height = GetClientSize().y;
    int labelTop = m_style == RIBBON_STYLE::LARGE ? height - labelHeight() : height;

    if( m_style != RIBBON_STYLE::LARGE )
    {
        // Centered single row
        int width = 0;

        for( const GROUP& group : m_groups )
            width += groupWidth( group ) + groupGap( this, m_style );

        x = std::max( FromDIP( 4 ), ( GetClientSize().x - width ) / 2 );
    }

    for( GROUP& group : m_groups )
    {
        int width = groupWidth( group );

        group.rect = wxRect( x, 0, width, height );
        group.labelRect = wxRect();

        if( m_style == RIBBON_STYLE::DROPDOWN )
        {
            int inset = FromDIP( DROPDOWN_INSET );

            group.rect.Deflate( 0, inset );

            for( ITEM& item : group.items )
                item.rect = wxRect();
        }
        else
        {
            int itemX = x;

            for( ITEM& item : group.items )
            {
                int itemW = itemWidth( item );
                item.rect = wxRect( itemX, 0, itemW, labelTop );
                itemX += itemW;
            }

            // The group name opens the menu of the rarer actions
            if( m_style == RIBBON_STYLE::LARGE && ( !group.more.empty() || !group.menuItems.empty() ) )
                group.labelRect = wxRect( x, labelTop, width, labelHeight() );
        }

        x += width + groupGap( this, m_style );
    }
}


bool SOLIDCRAFT_RIBBON::queryState( TOOL_ACTION* aAction, bool& aEnabled, bool& aChecked ) const
{
    // Same mechanism as the toolbars and menus of the frame (EDA_BASE_FRAME::HandleUpdateUIEvent)
    wxUpdateUIEvent event( aAction->GetUIId() );
    event.SetEventObject( const_cast<SOLIDCRAFT_RIBBON*>( this ) );

    m_frame->ProcessWindowEvent( event );

    bool enabled = event.GetSetEnabled() ? event.GetEnabled() : true;
    bool checked = event.GetSetChecked() ? event.GetChecked() : false;

    if( event.GetSetShown() && !event.GetShown() )
        enabled = false;

    bool changed = ( enabled != aEnabled ) || ( checked != aChecked );

    aEnabled = enabled;
    aChecked = checked;

    return changed;
}


void SOLIDCRAFT_RIBBON::updateStates()
{
    if( !m_frame )
        return;

    bool changed = false;

    for( GROUP& group : m_groups )
    {
        for( ITEM& item : group.items )
            changed |= queryState( item.action, item.enabled, item.checked );

        if( group.showChecked )
        {
            size_t shown = 0;

            for( size_t ii = 0; ii < group.items.size(); ++ii )
            {
                if( group.items[ii].checked )
                {
                    shown = ii;
                    break;
                }
            }

            changed |= shown != group.shownItem;
            group.shownItem = shown;
        }
    }

    if( changed )
        Refresh();
}


void SOLIDCRAFT_RIBBON::onTimer( wxTimerEvent& aEvent )
{
    if( IsShownOnScreen() )
        updateStates();
}


void SOLIDCRAFT_RIBBON::runAction( TOOL_ACTION* aAction, bool aChecked )
{
    if( !m_frame || !m_frame->GetToolManager() )
        return;

    TOOL_MANAGER* toolMgr = m_frame->GetToolManager();

    // As ACTION_TOOLBAR::onToolEvent(): clicking the button of the active tool cancels it
    if( aChecked && aAction->IsActivation() )
    {
        toolMgr->CancelTool();
    }
    else
    {
        TOOL_EVENT event = aAction->MakeEvent();
        event.SetHasPosition( false );
        toolMgr->ProcessEvent( event );
    }

    if( toolMgr->GetToolHolder() )
    {
        toolMgr->GetToolHolder()->RefreshCanvas();

        // Hotkeys and the started tool work on the canvas
        if( wxWindow* canvas = toolMgr->GetToolHolder()->GetToolCanvas() )
        {
            if( canvas->IsShownOnScreen() )
                canvas->SetFocus();
        }
    }

    updateStates();
}


void SOLIDCRAFT_RIBBON::showGroupMenu( GROUP& aGroup, const wxPoint& aPos )
{
    if( !m_frame )
        return;

    wxMenu* menu = new wxMenu;

    // Large style: only the rarer actions, the others are on the ribbon
    std::vector<TOOL_ACTION*> actions;

    if( m_style == RIBBON_STYLE::DROPDOWN )
    {
        for( const ITEM& item : aGroup.items )
            actions.push_back( item.action );
    }

    actions.insert( actions.end(), aGroup.more.begin(), aGroup.more.end() );

    for( TOOL_ACTION* action : actions )
    {
        bool enabled = true;
        bool checked = false;

        queryState( action, enabled, checked );

        wxMenuItem* menuItem = new wxMenuItem( menu, action->GetUIId(), action->GetMenuLabel(),
                                               action->GetTooltip( true ),
                                               checked ? wxITEM_CHECK : wxITEM_NORMAL );

        if( !checked && action->GetIcon() != BITMAPS::INVALID_BITMAP )
            menuItem->SetBitmap( KiBitmapBundle( action->GetIcon() ) );

        menu->Append( menuItem );

        if( checked )
            menuItem->Check( true );

        menuItem->Enable( enabled );
    }

    // Commands of the frame's menu bar (an item of a submenu brings the whole submenu)
    bool separate = menu->GetMenuItemCount() > 0;

    for( int id : aGroup.menuItems )
    {
        wxMenuItem* item = nullptr;
        wxMenu*     owner = SolidCraftFindMenuOf( m_frame->GetMenuBar(), id, &item );

        if( !owner || !item )
            continue;

        if( wxMenu* parent = owner->GetParent() )
        {
            for( wxMenuItem* candidate : parent->GetMenuItems() )
            {
                if( candidate->GetSubMenu() == owner )
                    item = candidate;
            }
        }

        if( menu->FindItem( item->GetId() ) )
            continue;

        if( separate )
        {
            menu->AppendSeparator();
            separate = false;
        }

        SolidCraftAppendCopy( menu, item, m_frame );
    }

    // Choices of a toolbar control of the editor (grid sizes, zoom levels)
    KIWAY_PLAYER* player = dynamic_cast<KIWAY_PLAYER*>( m_frame );
    wxWindow*     control = aGroup.controlId && player
                                    ? SolidCraftFindToolbarControl( player, aGroup.controlId )
                                    : nullptr;

    if( auto* choices = dynamic_cast<wxItemContainerImmutable*>( control ) )
    {
        SolidCraftUpdateControl( control );

        if( menu->GetMenuItemCount() )
            menu->AppendSeparator();

        int count = std::min( (int) choices->GetCount(), ID_CONTROL_ITEM_LAST - ID_CONTROL_ITEM_FIRST );

        for( int ii = 0; ii < count; ++ii )
        {
            wxMenuItem* item = menu->AppendRadioItem( ID_CONTROL_ITEM_FIRST + ii,
                                                      choices->GetString( ii ) );
            item->Check( choices->GetSelection() == ii );
        }
    }

    if( !menu->GetMenuItemCount() )
    {
        delete menu;
        return;
    }

    int selected = SolidCraftPopupMenu( this, aPos, menu );

    if( selected == wxID_NONE )
        return;

    // Run after the menu is gone (the command may open a dialog or start a tool)
    EDA_BASE_FRAME* frame = m_frame;
    int             controlId = aGroup.controlId;

    if( selected >= ID_CONTROL_ITEM_FIRST && selected <= ID_CONTROL_ITEM_LAST )
    {
        CallAfter(
                [this, frame, controlId, selected]()
                {
                    KIWAY_PLAYER* p = dynamic_cast<KIWAY_PLAYER*>( frame );

                    if( frame != m_frame || !p )
                        return;

                    if( wxWindow* ctrl = SolidCraftFindToolbarControl( p, controlId ) )
                        SolidCraftSelectControlItem( ctrl, selected - ID_CONTROL_ITEM_FIRST );
                } );

        return;
    }

    for( TOOL_ACTION* action : actions )
    {
        if( action->GetUIId() != selected )
            continue;

        bool enabled = true;
        bool checked = false;
        queryState( action, enabled, checked );

        CallAfter(
                [this, frame, action, checked]()
                {
                    if( frame == m_frame )
                        runAction( action, checked );
                } );

        return;
    }

    CallAfter(
            [this, frame, selected]()
            {
                if( frame == m_frame )
                    SolidCraftRunMenuItem( frame, selected );
            } );
}


SOLIDCRAFT_RIBBON::ITEM* SOLIDCRAFT_RIBBON::hitItem( const wxPoint& aPos )
{
    if( m_style == RIBBON_STYLE::DROPDOWN )
        return nullptr;

    for( GROUP& group : m_groups )
    {
        for( ITEM& item : group.items )
        {
            if( item.rect.Contains( aPos ) )
                return &item;
        }
    }

    return nullptr;
}


SOLIDCRAFT_RIBBON::GROUP* SOLIDCRAFT_RIBBON::hitGroupLabel( const wxPoint& aPos )
{
    for( GROUP& group : m_groups )
    {
        const wxRect& rect = m_style == RIBBON_STYLE::DROPDOWN ? group.rect : group.labelRect;

        if( rect.Contains( aPos ) )
            return &group;
    }

    return nullptr;
}


void SOLIDCRAFT_RIBBON::onMouse( wxMouseEvent& aEvent )
{
    wxPoint     pos = aEvent.GetPosition();
    ITEM*       item = hitItem( pos );
    GROUP*      group = item ? nullptr : hitGroupLabel( pos );
    const void* hit = item ? (const void*) item : (const void*) group;

    if( aEvent.Leaving() )
    {
        hit = nullptr;
        m_pressed = nullptr;
    }

    if( aEvent.LeftDown() || aEvent.LeftDClick() )
    {
        m_pressed = hit;
    }
    else if( aEvent.LeftUp() )
    {
        bool click = m_pressed && m_pressed == hit;

        m_pressed = nullptr;
        Refresh();

        if( click && item && item->enabled )
        {
            runAction( item->action, item->checked );
        }
        else if( click && group && m_style == RIBBON_STYLE::DROPDOWN )
        {
            if( group->HasDropDown() )
                showGroupMenu( *group, group->rect.GetBottomLeft() );
            else if( group->items.front().enabled )
                runAction( group->items.front().action, group->items.front().checked );
        }
        else if( click && group )
        {
            showGroupMenu( *group, group->labelRect.GetBottomLeft() );
        }
    }

    if( hit != m_hover )
    {
        m_hover = hit;

        if( item )
            SetToolTip( item->action->GetTooltip( true ) );
        else if( group && m_style == RIBBON_STYLE::DROPDOWN && !group->HasDropDown() )
            SetToolTip( group->items.front().action->GetTooltip( true ) );
        else if( group && m_style == RIBBON_STYLE::DROPDOWN )
            SetToolTip( group->name );
        else if( group )
            SetToolTip( wxString::Format( _( "More %s commands" ), group->name ) );
        else
            UnsetToolTip();
    }

    Refresh();
    aEvent.Skip();
}


void SOLIDCRAFT_RIBBON::onPaint( wxPaintEvent& aEvent )
{
    wxAutoBufferedPaintDC dc( this );

    // The navigation bar floats on the canvas: its own colour and a border
    bool     dropDown = m_style == RIBBON_STYLE::DROPDOWN;
    wxColour bg = dropDown ? GetBackgroundColour() : GetParent()->GetBackgroundColour();
    wxColour fg = GetForegroundColour();
    wxColour accent = SolidCraftAccentColour();
    wxColour grey = wxSystemSettings::GetColour( wxSYS_COLOUR_GRAYTEXT );
    wxColour separator = SolidCraftMix( bg, fg, 0.25 );

    dc.SetBackground( wxBrush( bg ) );
    dc.Clear();
    dc.SetFont( GetFont() );

    if( dropDown )
    {
        // Rounded (the window is clipped to the same shape, see updateShape())
        SolidCraftDrawRoundedRect( dc, GetClientRect(), dropDownRadius(), bg, separator );
    }

    int radius = FromDIP( 3 );

    auto drawHighlight =
            [&]( const wxRect& aRect, bool aChecked, const void* aKey )
            {
                bool pressed = m_pressed == aKey && m_hover == aKey;
                bool hover = m_hover == aKey;

                if( !aChecked && !pressed && !hover )
                    return;

                double   ratio = pressed ? 0.45 : aChecked ? 0.30 : 0.15;
                wxColour fill = SolidCraftMix( bg, accent, ratio );

                dc.SetBrush( wxBrush( fill ) );
                dc.SetPen( wxPen( aChecked ? SolidCraftMix( bg, accent, 0.7 ) : fill ) );
                dc.DrawRoundedRectangle( wxRect( aRect ).Deflate( FromDIP( 2 ) ), radius );
            };

    auto drawIcon =
            [&]( const ITEM& aItem, int aX, const wxRect& aRect, bool aTop )
            {
                const wxBitmapBundle& bundle = aItem.enabled ? aItem.bitmap : aItem.disabledBitmap;

                if( !bundle.IsOk() )
                    return;

                wxSize size = bundle.GetPreferredLogicalSizeFor( this );
                int    y = aTop ? aRect.y + FromDIP( 4 ) : aRect.y + ( aRect.height - size.y ) / 2;

                dc.DrawBitmap( bundle.GetBitmapFor( this ), aX < 0 ? aRect.x + ( aRect.width - size.x ) / 2
                                                                   : aX,
                               y, true );
            };

    if( dropDown )
    {
        for( GROUP& group : m_groups )
        {
            const ITEM& shown = group.items[std::min( group.shownItem, group.items.size() - 1 )];
            bool        checked = !group.HasDropDown() && shown.checked;

            drawHighlight( group.rect, checked, &group );
            drawIcon( shown, group.rect.x + FromDIP( 5 ), group.rect, false );

            if( group.HasDropDown() )
            {
                wxRect arrow( group.rect.GetRight() - FromDIP( 12 ), group.rect.y, FromDIP( 10 ),
                              group.rect.height );
                wxRendererNative::Get().DrawDropArrow( this, dc, arrow );
            }
        }

        return;
    }

    bool large = m_style == RIBBON_STYLE::LARGE;

    for( size_t gg = 0; gg < m_groups.size(); ++gg )
    {
        GROUP& group = m_groups[gg];

        for( ITEM& item : group.items )
        {
            drawHighlight( item.rect, item.checked, &item );
            drawIcon( item, -1, item.rect, large );

            if( !large )
                continue;

            wxSize text = dc.GetTextExtent( item.caption );

            dc.SetTextForeground( item.enabled ? fg : grey );
            dc.DrawText( item.caption, item.rect.x + ( item.rect.width - text.x ) / 2,
                         item.rect.y + FromDIP( 8 + iconSize() ) );
        }

        if( large )
        {
            // Group name, with the menu arrow if the group has rarer actions
            bool   hasMenu = !group.labelRect.IsEmpty();
            wxRect nameRect( group.rect.x, group.rect.GetBottom() + 1 - labelHeight(),
                             group.rect.width, labelHeight() );

            if( hasMenu )
                drawHighlight( group.labelRect, false, &group );

            int    arrowWidth = hasMenu ? FromDIP( 12 ) : 0;
            wxSize text = dc.GetTextExtent( group.name );
            int    textX = nameRect.x + ( nameRect.width - text.x - arrowWidth ) / 2;
            int    textY = nameRect.y + ( nameRect.height - text.y ) / 2;

            dc.SetTextForeground( SolidCraftMix( bg, fg, 0.75 ) );
            dc.DrawText( group.name, textX, textY );

            if( hasMenu )
            {
                wxRect arrow( textX + text.x + FromDIP( 2 ), nameRect.y, FromDIP( 10 ),
                              nameRect.height );
                wxRendererNative::Get().DrawDropArrow( this, dc, arrow );
            }
        }

        // Separator
        if( gg + 1 < m_groups.size() )
        {
            int x = group.rect.GetRight() + FromDIP( 5 );
            int margin = large ? FromDIP( 6 ) : FromDIP( 4 );

            dc.SetPen( wxPen( separator ) );
            dc.DrawLine( x, margin, x, group.rect.GetBottom() - margin );
        }
    }
}
