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

#include "solidcraft_color_theme.h"

#include <layer_ids.h>
#include <settings/color_settings.h>

#include <wx/colour.h>


const wxString SOLIDCRAFT_KICAD_DEFAULT_THEME = wxS( "_builtin_kicad_default" );


namespace
{

/// Dracula palette (https://draculatheme.com)
const wxString BACKGROUND = wxS( "#282a36" );
const wxString DARKER     = wxS( "#21222c" );
const wxString BODY       = wxS( "#343746" );
const wxString SELECTION  = wxS( "#44475a" );
const wxString FOREGROUND = wxS( "#f8f8f2" );
const wxString COMMENT    = wxS( "#6272a4" );
const wxString CYAN       = wxS( "#8be9fd" );
const wxString GREEN      = wxS( "#50fa7b" );
const wxString ORANGE     = wxS( "#ffb86c" );
const wxString PINK       = wxS( "#ff79c6" );
const wxString PURPLE     = wxS( "#bd93f9" );
const wxString RED        = wxS( "#ff5555" );
const wxString YELLOW     = wxS( "#f1fa8c" );


KIGFX::COLOR4D colour( const wxString& aHex, double aAlpha = 1.0 )
{
    return KIGFX::COLOR4D( wxColour( aHex ) ).WithAlpha( aAlpha );
}


/**
 * The theme: the colours of the KiCad default theme (its parameter defaults), then the Dracula
 * colours.  Without parameters (as the built-in classic theme): never loaded from or saved to a
 * file, so reloading the settings doesn't reset the colours.
 */
class SOLIDCRAFT_COLOR_THEME : public COLOR_SETTINGS
{
public:
    explicit SOLIDCRAFT_COLOR_THEME( const wxString& aFilename ) :
            COLOR_SETTINGS( aFilename )
    {
        SetReadOnly( true );
        Load(); // the default colours from the parameter defaults

        for( PARAM_BASE* param : m_params )
            delete param;

        m_params.clear();

        SetName( wxS( "SolidCraft Dracula" ) );
        setSchematicColours();
        setBoardColours();
    }

private:
    void setSchematicColours()
    {
        SetColor( LAYER_SCHEMATIC_BACKGROUND,   colour( BACKGROUND ) );
        SetColor( LAYER_SCHEMATIC_GRID,         colour( COMMENT ) );
        SetColor( LAYER_SCHEMATIC_GRID_AXES,    colour( PURPLE ) );
        SetColor( LAYER_SCHEMATIC_CURSOR,       colour( FOREGROUND ) );
        SetColor( LAYER_SCHEMATIC_DRAWINGSHEET, colour( PURPLE, 0.6 ) );
        SetColor( LAYER_SCHEMATIC_PAGE_LIMITS,  colour( SELECTION ) );
        SetColor( LAYER_SCHEMATIC_AUX_ITEMS,    colour( FOREGROUND ) );
        SetColor( LAYER_SCHEMATIC_ANCHOR,       colour( PINK ) );

        SetColor( LAYER_WIRE,              colour( GREEN ) );
        SetColor( LAYER_BUS,               colour( PURPLE ) );
        SetColor( LAYER_JUNCTION,          colour( GREEN ) );
        SetColor( LAYER_BUS_JUNCTION,      colour( PURPLE ) );
        SetColor( LAYER_DEVICE,            colour( PINK ) );
        SetColor( LAYER_DEVICE_BACKGROUND, colour( BODY ) );
        SetColor( LAYER_PIN,               colour( PINK ) );
        SetColor( LAYER_PINNAM,            colour( CYAN ) );
        SetColor( LAYER_PINNUM,            colour( COMMENT ) );
        SetColor( LAYER_REFERENCEPART,     colour( CYAN ) );
        SetColor( LAYER_VALUEPART,         colour( CYAN ) );
        SetColor( LAYER_FIELDS,            colour( PURPLE ) );
        SetColor( LAYER_LOCLABEL,          colour( FOREGROUND ) );
        SetColor( LAYER_GLOBLABEL,         colour( ORANGE ) );
        SetColor( LAYER_HIERLABEL,         colour( YELLOW ) );
        SetColor( LAYER_INTERSHEET_REFS,   colour( COMMENT ) );
        SetColor( LAYER_NETCLASS_REFS,     colour( COMMENT ) );
        SetColor( LAYER_SHEET,             colour( PURPLE ) );
        SetColor( LAYER_SHEETNAME,         colour( CYAN ) );
        SetColor( LAYER_SHEETFILENAME,     colour( COMMENT ) );
        SetColor( LAYER_SHEETFIELDS,       colour( PURPLE ) );
        SetColor( LAYER_SHEETLABEL,        colour( YELLOW ) );
        SetColor( LAYER_NOTES,             colour( COMMENT ) );
        SetColor( LAYER_PRIVATE_NOTES,     colour( COMMENT ) );
        SetColor( LAYER_NOCONNECT,         colour( CYAN ) );
        SetColor( LAYER_DANGLING,          colour( RED ) );
        SetColor( LAYER_RULE_AREAS,        colour( PURPLE ) );
        SetColor( LAYER_OP_VOLTAGES,       colour( ORANGE ) );
        SetColor( LAYER_OP_CURRENTS,       colour( ORANGE ) );

        SetColor( LAYER_ERC_ERR,           colour( RED, 0.8 ) );
        SetColor( LAYER_ERC_WARN,          colour( ORANGE, 0.8 ) );
        SetColor( LAYER_ERC_EXCLUSION,     colour( COMMENT, 0.8 ) );

        SetColor( LAYER_SELECTION_SHADOWS, colour( PURPLE, 0.8 ) );
        SetColor( LAYER_BRIGHTENED,        colour( ORANGE ) );
        SetColor( LAYER_HOVERED,           colour( CYAN ) );
        SetColor( LAYER_HIDDEN,            colour( COMMENT ) );
    }

    void setBoardColours()
    {
        SetColor( LAYER_PCB_BACKGROUND, colour( DARKER ) );
        SetColor( LAYER_GRID,           colour( COMMENT ) );
        SetColor( LAYER_GRID_AXES,      colour( PURPLE ) );
        SetColor( LAYER_CURSOR,         colour( FOREGROUND ) );
        SetColor( LAYER_DRAWINGSHEET,   colour( PURPLE, 0.6 ) );
        SetColor( LAYER_PAGE_LIMITS,    colour( SELECTION ) );
        SetColor( LAYER_AUX_ITEMS,      colour( FOREGROUND ) );
        SetColor( LAYER_ANCHOR,         colour( PINK ) );
        SetColor( LAYER_RATSNEST,       colour( FOREGROUND, 0.45 ) );

        SetColor( F_Cu, colour( RED, 0.85 ) );
        SetColor( B_Cu, colour( CYAN, 0.85 ) );

        const wxString inner[] = { GREEN, ORANGE, PURPLE, YELLOW, PINK, COMMENT };

        for( int i = 0; i < 30; ++i )
            SetColor( In1_Cu + 2 * i, colour( inner[i % 6], 0.85 ) );

        SetColor( F_SilkS,   colour( FOREGROUND ) );
        SetColor( B_SilkS,   colour( PINK ) );
        SetColor( F_Mask,    colour( PURPLE, 0.4 ) );
        SetColor( B_Mask,    colour( GREEN, 0.4 ) );
        SetColor( F_Paste,   colour( ORANGE, 0.6 ) );
        SetColor( B_Paste,   colour( CYAN, 0.6 ) );
        SetColor( Edge_Cuts, colour( YELLOW ) );
        SetColor( Margin,    colour( PINK ) );
        SetColor( F_CrtYd,   colour( PINK ) );
        SetColor( B_CrtYd,   colour( CYAN ) );
        SetColor( F_Fab,     colour( COMMENT ) );
        SetColor( B_Fab,     colour( SELECTION ) );
        SetColor( Dwgs_User, colour( PURPLE ) );
        SetColor( Cmts_User, colour( CYAN ) );
        SetColor( Eco1_User, colour( GREEN ) );
        SetColor( Eco2_User, colour( ORANGE ) );

        SetColor( LAYER_VIA_THROUGH,      colour( FOREGROUND, 0.8 ) );
        SetColor( LAYER_VIA_BURIED,       colour( PURPLE, 0.8 ) );
        SetColor( LAYER_VIA_BLIND,        colour( PINK, 0.8 ) );
        SetColor( LAYER_VIA_MICROVIA,     colour( CYAN, 0.8 ) );
        SetColor( LAYER_VIA_HOLES,        colour( ORANGE ) );
        SetColor( LAYER_VIA_HOLEWALLS,    colour( FOREGROUND ) );
        SetColor( LAYER_PAD_PLATEDHOLES,  colour( ORANGE ) );
        SetColor( LAYER_PAD_HOLEWALLS,    colour( FOREGROUND ) );
        SetColor( LAYER_NON_PLATEDHOLES,  colour( YELLOW ) );

        SetColor( LAYER_SELECT_OVERLAY,      colour( PURPLE ) );
        SetColor( LAYER_LOCKED_ITEM_SHADOW,  colour( FOREGROUND, 0.3 ) );
        SetColor( LAYER_CONFLICTS_SHADOW,    colour( RED, 0.5 ) );
        SetColor( LAYER_DRC_ERROR,           colour( RED, 0.8 ) );
        SetColor( LAYER_DRC_WARNING,         colour( ORANGE, 0.8 ) );
    }
};

} // namespace


COLOR_SETTINGS* CreateSolidCraftColorTheme( const wxString& aFilename )
{
    return new SOLIDCRAFT_COLOR_THEME( aFilename );
}
