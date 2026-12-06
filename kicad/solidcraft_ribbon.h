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

#ifndef SOLIDCRAFT_RIBBON_H
#define SOLIDCRAFT_RIBBON_H

#include <frame_type.h>

#include <string>
#include <vector>

#include <wx/bmpbndl.h>
#include <wx/panel.h>
#include <wx/timer.h>

class EDA_BASE_FRAME;
class TOOL_ACTION;


/// A button of a ribbon group: a tool action given by name (actions live in the kifaces).
struct RIBBON_ITEM_DEF
{
    std::string action;
    wxString    caption;    ///< short caption under the icon; empty: the action's friendly name
};


struct RIBBON_GROUP_DEF
{
    wxString                     name;
    std::vector<RIBBON_ITEM_DEF> items;    ///< buttons shown in the ribbon
    std::vector<std::string>     more;     ///< rarer actions, in the group menu (name ▾)

    /// Items of the frame's menu bar added to the group menu (by id; an item of a submenu adds
    /// the whole submenu): commands which are not tool actions.
    std::vector<int>             menuItems = {};

    /// Dropdown style: id of a toolbar control (e.g. the grid selector) whose choices are added
    /// to the group menu.
    int                          controlId = 0;

    /// Dropdown style: the button shows the icon of the checked action (e.g. the units).
    bool                         showChecked = false;
};


using RIBBON_LAYOUT_DEF = std::vector<RIBBON_GROUP_DEF>;


/**
 * @return the ribbon layout of an editor frame type, or of Home for KICAD_MAIN_FRAME_T (nullptr
 *         if there is none).
 */
const RIBBON_LAYOUT_DEF* GetRibbonLayout( FRAME_T aFrameType );

/**
 * @return the content of the view bar (bottom of an editor page) of an editor frame type
 *         (nullptr if there is none).  Group names and captions are not used.
 */
const RIBBON_LAYOUT_DEF* GetViewBarLayout( FRAME_T aFrameType );

/// Look of a SOLIDCRAFT_RIBBON
enum class RIBBON_STYLE
{
    LARGE,      ///< large icons with captions, group names below (menu of the rarer actions)
    COMPACT,    ///< a row of small icons, no captions or group names
    DROPDOWN    ///< one small button per group, with the menu of its actions (navigation bar)
};


/**
 * @return the quick access buttons (save, undo, redo) of the top row of the shell bar for an
 *         editor frame type (nullptr if there are none).
 */
const RIBBON_LAYOUT_DEF* GetQuickBarLayout( FRAME_T aFrameType );


/**
 * Ribbon of the single-window UI: groups of large buttons with captions, the group name below
 * with a menu of all its actions.
 *
 * The buttons run the TOOL_ACTIONs of a frame (an editor, or the project manager for Home) as
 * its toolbars do, and take their enabled/checked state from the frame's UI update handlers.
 */
class SOLIDCRAFT_RIBBON : public wxPanel
{
public:
    /**
     * @param aIconSize icon size in DIPs; 0: 32 for the large style, 16 otherwise.
     */
    SOLIDCRAFT_RIBBON( wxWindow* aParent, RIBBON_STYLE aStyle = RIBBON_STYLE::LARGE,
                       int aIconSize = 0 );
    ~SOLIDCRAFT_RIBBON() override;

    /// Show the buttons of \a aLayout for \a aFrame (nullptr: empty ribbon).
    void SetFrame( EDA_BASE_FRAME* aFrame, const RIBBON_LAYOUT_DEF* aLayout );

    EDA_BASE_FRAME* GetFrame() const { return m_frame; }

    bool AcceptsFocus() const override { return false; }

protected:
    wxSize DoGetBestSize() const override;

private:
    struct ITEM
    {
        TOOL_ACTION*   action;
        wxString       caption;
        wxBitmapBundle bitmap;
        wxBitmapBundle disabledBitmap;
        wxRect         rect;
        bool           enabled = true;
        bool           checked = false;
    };

    struct GROUP
    {
        wxString                  name;
        std::vector<ITEM>         items;
        std::vector<TOOL_ACTION*> more;
        std::vector<int>          menuItems;
        int                       controlId = 0;
        bool                      showChecked = false;
        size_t                    shownItem = 0;  ///< dropdown: item whose icon is shown
        wxRect                    rect;         ///< whole group (dropdown: the button)
        wxRect                    labelRect;    ///< group name (opens the group menu)

        /// Dropdown: the button opens a menu (otherwise it runs the only action).
        bool HasDropDown() const
        {
            return items.size() + more.size() > 1 || !menuItems.empty() || controlId;
        }
    };

    void layoutItems();
    void updateStates();
    void runAction( TOOL_ACTION* aAction, bool aChecked );
    void showGroupMenu( GROUP& aGroup, const wxPoint& aPos );
    bool queryState( TOOL_ACTION* aAction, bool& aEnabled, bool& aChecked ) const;

    ITEM*  hitItem( const wxPoint& aPos );
    GROUP* hitGroupLabel( const wxPoint& aPos );

    void onPaint( wxPaintEvent& aEvent );

    /// Corner radius of the drop-down (navigation) bar.
    int dropDownRadius() const { return FromDIP( 8 ); }

    /// Clip the drop-down bar to its rounded shape.
    void updateShape();
    void onMouse( wxMouseEvent& aEvent );
    void onTimer( wxTimerEvent& aEvent );

    /// Icon size in DIPs.
    int iconSize() const { return m_iconSize; }

    int itemWidth( const ITEM& aItem ) const;
    int groupWidth( const GROUP& aGroup ) const;
    int labelHeight() const;

    RIBBON_STYLE       m_style;
    int                m_iconSize;
    EDA_BASE_FRAME*    m_frame;
    std::vector<GROUP> m_groups;
    wxTimer            m_timer;

    const void*        m_hover;     ///< hovered ITEM or GROUP label
    const void*        m_pressed;   ///< pressed ITEM or GROUP label
};

#endif // SOLIDCRAFT_RIBBON_H
