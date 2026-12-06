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

#ifndef SOLIDCRAFT_THEME_H
#define SOLIDCRAFT_THEME_H

#include <wx/colour.h>

/**
 * Colours of the single-window UI: the "Dracula" palette.
 */
namespace SOLIDCRAFT_COLOURS
{
    const wxColour BACKGROUND( 0x19, 0x1a, 0x21 );   ///< around the cards
    const wxColour DARKER( 0x21, 0x22, 0x2c );       ///< inputs, lists
    const wxColour CARD( 0x28, 0x2a, 0x36 );         ///< cards, windows, buttons
    const wxColour SELECTION( 0x44, 0x47, 0x5a );    ///< selection, hover
    const wxColour FOREGROUND( 0xf8, 0xf8, 0xf2 );   ///< text
    const wxColour COMMENT( 0x62, 0x72, 0xa4 );      ///< grey text
    const wxColour PURPLE( 0xbd, 0x93, 0xf9 );       ///< accent
    const wxColour PINK( 0xff, 0x79, 0xc6 );
    const wxColour CYAN( 0x8b, 0xe9, 0xfd );
    const wxColour GREEN( 0x50, 0xfa, 0x7b );
    const wxColour ORANGE( 0xff, 0xb8, 0x6c );
    const wxColour RED( 0xff, 0x55, 0x55 );
    const wxColour YELLOW( 0xf1, 0xfa, 0x8c );
}


/**
 * Turn on the dark mode of the application with the colours of the single-window UI (all
 * windows of the process, the editors included).
 */
void SolidCraftEnableDarkMode();

#endif // SOLIDCRAFT_THEME_H
