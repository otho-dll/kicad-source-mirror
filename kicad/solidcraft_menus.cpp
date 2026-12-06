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

#include "solidcraft_menus.h"

#include <eda_base_frame.h>
#include <tool/action_manager.h>
#include <tool/tool_action.h>
#include <tool/tool_manager.h>

#include <functional>
#include <memory>

#include <wx/menu.h>
#include <wx/window.h>


std::set<int> SolidCraftLayoutIds( EDA_BASE_FRAME* aFrame, const RIBBON_LAYOUT_DEF* aLayout )
{
    std::set<int> ids;

    if( !aFrame || !aLayout || !aFrame->GetToolManager() )
        return ids;

    ACTION_MANAGER* actionMgr = aFrame->GetToolManager()->GetActionManager();

    auto add =
            [&]( const std::string& aName )
            {
                if( TOOL_ACTION* action = actionMgr->FindAction( aName ) )
                    ids.insert( action->GetUIId() );
            };

    for( const RIBBON_GROUP_DEF& group : *aLayout )
    {
        for( const RIBBON_ITEM_DEF& item : group.items )
            add( item.action );

        for( const std::string& name : group.more )
            add( name );

        for( int id : group.menuItems )
            ids.insert( id );
    }

    return ids;
}


bool SolidCraftMenuHasItems( wxMenu* aMenu, const std::set<int>& aExclude )
{
    for( wxMenuItem* item : aMenu->GetMenuItems() )
    {
        if( item->IsSeparator() || aExclude.count( item->GetId() ) )
            continue;

        if( !item->GetSubMenu() || SolidCraftMenuHasItems( item->GetSubMenu(), aExclude ) )
            return true;
    }

    return false;
}


/// Through the frame, as for its menu bar: the tool dispatcher of the frame's module passes it
/// to the ACTION_MENU (which updates itself when opened, and needs to know that a command comes
/// from a menu and not from a hotkey).
static void sendMenuEvent( EDA_BASE_FRAME* aFrame, wxEventType aType, int aId, wxMenu* aMenu )
{
    wxMenuEvent event( aType, aId, aMenu );
    event.SetEventObject( aMenu );
    aFrame->GetEventHandler()->ProcessEvent( event );
}


/// The copies don't send their events to the window showing them (whose handlers would apply to
/// these ids): the selection is handled by SolidCraftPopupMenu(), the states are already set.
static void isolate( wxMenu* aCopy )
{
    aCopy->Bind( wxEVT_UPDATE_UI, []( wxUpdateUIEvent& ) {} );
    aCopy->Bind( wxEVT_MENU_OPEN, []( wxMenuEvent& ) {} );
    aCopy->Bind( wxEVT_MENU_CLOSE, []( wxMenuEvent& ) {} );
    aCopy->Bind( wxEVT_MENU_HIGHLIGHT, []( wxMenuEvent& ) {} );
}


static wxMenuItem* copyItem( wxMenu* aMenu, wxMenuItem* aItem, wxMenu* aSubMenu,
                             EDA_BASE_FRAME* aFrame )
{
    wxMenuItem* copy = new wxMenuItem( aMenu, aItem->GetId(), aItem->GetItemLabel(),
                                       aItem->GetHelp(),
                                       aSubMenu ? wxITEM_NORMAL : aItem->GetKind(), aSubMenu );

    if( aItem->GetBitmapBundle().IsOk() )
        copy->SetBitmap( aItem->GetBitmapBundle() );

    aMenu->Append( copy );

    // State as the frame would set it in its menu bar
    bool enabled = aItem->IsEnabled();
    bool checked = aItem->IsCheckable() && aItem->IsChecked();

    if( !aSubMenu )
    {
        wxUpdateUIEvent update( aItem->GetId() );
        update.SetEventObject( aFrame );
        aFrame->ProcessWindowEvent( update );

        if( update.GetSetEnabled() )
            enabled = update.GetEnabled();

        if( update.GetSetChecked() )
            checked = update.GetChecked();
    }

    copy->Enable( enabled );

    if( copy->IsCheckable() )
        copy->Check( checked );

    return copy;
}


wxMenu* SolidCraftCopyMenu( wxMenu* aSource, EDA_BASE_FRAME* aFrame,
                            const std::set<int>& aExclude )
{
    sendMenuEvent( aFrame, wxEVT_MENU_OPEN, 0, aSource );

    std::unique_ptr<wxMenu> copy = std::make_unique<wxMenu>();
    bool                    separator = false;

    for( wxMenuItem* item : aSource->GetMenuItems() )
    {
        if( item->IsSeparator() )
        {
            // Only between items
            separator = copy->GetMenuItemCount() > 0;
            continue;
        }

        if( aExclude.count( item->GetId() ) )
            continue;

        wxMenu* subMenu = nullptr;

        if( item->GetSubMenu() )
        {
            subMenu = SolidCraftCopyMenu( item->GetSubMenu(), aFrame, aExclude );

            if( !subMenu )
                continue;
        }

        if( separator )
        {
            copy->AppendSeparator();
            separator = false;
        }

        copyItem( copy.get(), item, subMenu, aFrame );
    }

    sendMenuEvent( aFrame, wxEVT_MENU_CLOSE, 0, aSource );

    if( copy->GetMenuItemCount() == 0 )
        return nullptr;

    isolate( copy.get() );
    return copy.release();
}


void SolidCraftAppendCopy( wxMenu* aMenu, wxMenuItem* aItem, EDA_BASE_FRAME* aFrame )
{
    wxMenu* subMenu = nullptr;

    if( aItem->GetSubMenu() )
    {
        subMenu = SolidCraftCopyMenu( aItem->GetSubMenu(), aFrame, {} );

        if( !subMenu )
            return;
    }

    copyItem( aMenu, aItem, subMenu, aFrame );
}


wxMenu* SolidCraftFindMenuOf( wxMenuBar* aMenuBar, int aId, wxMenuItem** aItem )
{
    if( !aMenuBar )
        return nullptr;

    wxMenu*     menu = nullptr;
    wxMenuItem* item = aMenuBar->FindItem( aId, &menu );

    if( aItem )
        *aItem = item;

    return item ? menu : nullptr;
}


int SolidCraftPopupMenu( wxWindow* aWindow, const wxPoint& aPos, wxMenu* aMenu )
{
    std::unique_ptr<wxMenu> menu( aMenu );
    int                     selected = wxID_NONE;

    isolate( menu.get() );

    std::function<void( wxMenu* )> bindSelection =
            [&]( wxMenu* aSubMenu )
            {
                aSubMenu->Bind( wxEVT_MENU,
                                [&selected]( wxCommandEvent& aEvent )
                                {
                                    selected = aEvent.GetId();
                                } );

                for( wxMenuItem* item : aSubMenu->GetMenuItems() )
                {
                    if( item->GetSubMenu() )
                        bindSelection( item->GetSubMenu() );
                }
            };

    bindSelection( menu.get() );
    aWindow->PopupMenu( menu.get(), aPos );

    return selected;
}


void SolidCraftRunMenuItem( EDA_BASE_FRAME* aFrame, int aId )
{
    wxMenuItem* item = nullptr;
    wxMenu*     menu = SolidCraftFindMenuOf( aFrame->GetMenuBar(), aId, &item );

    if( !menu || !item )
        return;

    // As wxWidgets does for a menu bar item: the menu first (ACTION_MENU runs the tool action),
    // then the frame (plain wxEVT_MENU handlers).
    sendMenuEvent( aFrame, wxEVT_MENU_OPEN, 0, menu );
    sendMenuEvent( aFrame, wxEVT_MENU_HIGHLIGHT, aId, menu );
    sendMenuEvent( aFrame, wxEVT_MENU_CLOSE, 0, menu );

    if( item->IsCheckable() )
        item->Check( !item->IsChecked() );

    wxCommandEvent event( wxEVT_MENU, aId );
    event.SetEventObject( menu );

    if( item->IsCheckable() )
        event.SetInt( item->IsChecked() ? 1 : 0 );

    event.SetWillBeProcessedAgain();

    if( !menu->ProcessEvent( event ) )
    {
        event.Skip( false );
        aFrame->GetEventHandler()->ProcessEvent( event );
    }
}
