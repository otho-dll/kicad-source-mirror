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

#include "solidcraft_theme.h"

#include <kiplatform/app.h>

#include <wx/app.h>
#include <wx/pen.h>
#include <wx/settings.h>

#if defined( __WXMSW__ ) && wxCHECK_VERSION( 3, 3, 0 )
#include <wx/msw/darkmode.h>


/// The system colours of the dark mode, in the Dracula palette
class SOLIDCRAFT_DARK_MODE_SETTINGS : public wxDarkModeSettings
{
public:
    wxColour GetColour( wxSystemColour aIndex ) override
    {
        using namespace SOLIDCRAFT_COLOURS;

        switch( aIndex )
        {
        case wxSYS_COLOUR_BTNFACE:
        case wxSYS_COLOUR_MENUBAR:
        case wxSYS_COLOUR_MENU:
        case wxSYS_COLOUR_ACTIVECAPTION:
        case wxSYS_COLOUR_INACTIVECAPTION:
        case wxSYS_COLOUR_GRADIENTACTIVECAPTION:
        case wxSYS_COLOUR_GRADIENTINACTIVECAPTION:
            return CARD;

        case wxSYS_COLOUR_WINDOW:
        case wxSYS_COLOUR_LISTBOX:
            return DARKER;

        case wxSYS_COLOUR_APPWORKSPACE:
        case wxSYS_COLOUR_DESKTOP:
        case wxSYS_COLOUR_3DDKSHADOW:
            return BACKGROUND;

        case wxSYS_COLOUR_BTNSHADOW:
        case wxSYS_COLOUR_3DLIGHT:
        case wxSYS_COLOUR_BTNHIGHLIGHT:
        case wxSYS_COLOUR_ACTIVEBORDER:
        case wxSYS_COLOUR_INACTIVEBORDER:
        case wxSYS_COLOUR_WINDOWFRAME:
        case wxSYS_COLOUR_INFOBK:
        case wxSYS_COLOUR_HIGHLIGHT:
        case wxSYS_COLOUR_MENUHILIGHT:
            return SELECTION;

        case wxSYS_COLOUR_WINDOWTEXT:
        case wxSYS_COLOUR_BTNTEXT:
        case wxSYS_COLOUR_MENUTEXT:
        case wxSYS_COLOUR_CAPTIONTEXT:
        case wxSYS_COLOUR_INACTIVECAPTIONTEXT:
        case wxSYS_COLOUR_HIGHLIGHTTEXT:
        case wxSYS_COLOUR_INFOTEXT:
        case wxSYS_COLOUR_LISTBOXTEXT:
        case wxSYS_COLOUR_LISTBOXHIGHLIGHTTEXT:
            return FOREGROUND;

        case wxSYS_COLOUR_GRAYTEXT:
            return COMMENT;

        case wxSYS_COLOUR_HOTLIGHT:
            return PURPLE;

        default:
            return wxDarkModeSettings::GetColour( aIndex );
        }
    }

    wxColour GetMenuColour( wxMenuColour aWhich ) override
    {
        using namespace SOLIDCRAFT_COLOURS;

        switch( aWhich )
        {
        case wxMenuColour::StandardFg: return FOREGROUND;
        case wxMenuColour::StandardBg: return CARD;
        case wxMenuColour::DisabledFg: return COMMENT;
        case wxMenuColour::HotBg:      return SELECTION;
        default:                       return wxDarkModeSettings::GetMenuColour( aWhich );
        }
    }

    wxPen GetBorderPen() override
    {
        return wxPen( SOLIDCRAFT_COLOURS::SELECTION );
    }
};
#endif


void SolidCraftEnableDarkMode()
{
#if defined( __WXMSW__ ) && wxCHECK_VERSION( 3, 3, 0 )
    wxTheApp->MSWEnableDarkMode( wxApp::DarkMode_Always, new SOLIDCRAFT_DARK_MODE_SETTINGS() );
#else
    KIPLATFORM::APP::EnableDarkMode( true );
#endif
}
