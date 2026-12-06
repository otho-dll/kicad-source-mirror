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

#ifndef SOLIDCRAFT_MENUS_H
#define SOLIDCRAFT_MENUS_H

/*
 * Menus of the single-window UI.
 *
 * The menu bars of the frames are not attached to any window (the shell shows their menus as
 * buttons, the ribbon includes some of their items), and menus attached to a menu bar can't
 * be popped up: copies are shown instead, and a chosen item is run in the original menu as if
 * selected there.
 */

#include <set>

#include <wx/gdicmn.h>

#include "solidcraft_ribbon.h"

class EDA_BASE_FRAME;
class wxMenu;
class wxMenuBar;
class wxMenuItem;
class wxWindow;


/// @return the UI ids of the actions of \a aLayout known to \a aFrame (items and group menus).
std::set<int> SolidCraftLayoutIds( EDA_BASE_FRAME* aFrame, const RIBBON_LAYOUT_DEF* aLayout );

/// @return true if \a aMenu has an item (other than a separator) not in \a aExclude.
bool SolidCraftMenuHasItems( wxMenu* aMenu, const std::set<int>& aExclude );

/**
 * Copy \a aSource (updated first, as when opened) with the item states of \a aFrame, without
 * the items of \a aExclude, empty submenus and needless separators.
 *
 * @return the copy, or nullptr if nothing is left.
 */
wxMenu* SolidCraftCopyMenu( wxMenu* aSource, EDA_BASE_FRAME* aFrame,
                            const std::set<int>& aExclude );

/// Append a copy of \a aItem (a submenu item is copied with its submenu) to \a aMenu.
void SolidCraftAppendCopy( wxMenu* aMenu, wxMenuItem* aItem, EDA_BASE_FRAME* aFrame );

/**
 * @return the menu of \a aMenuBar holding the item \a aId (searched in submenus too), or nullptr.
 * @param aItem receives the item.
 */
wxMenu* SolidCraftFindMenuOf( wxMenuBar* aMenuBar, int aId, wxMenuItem** aItem = nullptr );

/**
 * Pop up \a aMenu (deleted afterwards) at \a aPos of \a aWindow.
 *
 * @return the id of the chosen item, or wxID_NONE.
 */
int SolidCraftPopupMenu( wxWindow* aWindow, const wxPoint& aPos, wxMenu* aMenu );

/**
 * Run the item \a aId of the menu bar of \a aFrame as if selected in it (nothing if the menu
 * bar has no such item).
 */
void SolidCraftRunMenuItem( EDA_BASE_FRAME* aFrame, int aId );

#endif // SOLIDCRAFT_MENUS_H
