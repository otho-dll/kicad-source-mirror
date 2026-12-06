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

#ifndef SOLIDCRAFT_COLOR_THEME_H
#define SOLIDCRAFT_COLOR_THEME_H

#include <wx/string.h>

class COLOR_SETTINGS;

/// File name under which the original "KiCad Default" theme stays available in the
/// single-window UI (the Dracula theme takes the name of the default one).
extern const wxString SOLIDCRAFT_KICAD_DEFAULT_THEME;

/**
 * Create the built-in "SolidCraft Dracula" colour theme of the single-window UI (SolidCraftUI):
 * the KiCad default colours with the Dracula palette for the canvas of the schematic and board
 * editors.  Read only and not backed by a file.
 *
 * @param aFilename the name it is registered under (the default theme's).
 */
COLOR_SETTINGS* CreateSolidCraftColorTheme( const wxString& aFilename );

#endif // SOLIDCRAFT_COLOR_THEME_H
