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

#ifndef MODERN_UI_HOME_H
#define MODERN_UI_HOME_H

#include <wx/panel.h>
#include <wx/timer.h>

class KICAD_MANAGER_FRAME;
class MODERN_UI_CARD;
class MODERN_UI_SCROLL_AREA;
class TOOL_ACTION;
class wxScrolledWindow;
class wxSizer;
class wxWindow;


/**
 * Start page of the single-window UI (Home), a full page without the workspace bar:
 *
 * - on the left a side menu (card): "Back to <editor>", the project commands (new, open,
 *   archive, close...), the tools, the preferences and the help;
 * - on the right "Start": tiles to create a project (blank or from a template; both open the
 *   schematic), open one and import one from another EDA tool, then the recent projects.
 */
class HOME_PANEL : public wxPanel
{
public:
    HOME_PANEL( wxWindow* aParent, KICAD_MANAGER_FRAME* aFrame );
    ~HOME_PANEL() override;

    /// Update the side menu and the recent projects (if they changed).
    void UpdateContent();

private:
    void     buildSide();
    void     buildRecent();
    wxString contentSignature() const;

    bool     isProjectOpen() const;

    /// Run \a aAction after the current event; then open the editor of the project if the
    /// action opened another project (and \a aOpenEditor).
    void     runAction( const TOOL_ACTION& aAction, bool aOpenEditor = false );

    /// Create an empty project (asks for its file) and open its schematic.
    void     newBlankProject();

    /// Open the project \a aPath (the open one: back to its editor) and its editor.
    void     openRecent( const wxString& aPath );

    /// Display the schematic of the open project (the board if it has only a board).
    void     openEditor();

    void     popupImportMenu( wxWindow* aButton );

    KICAD_MANAGER_FRAME* m_frame;
    MODERN_UI_CARD*     m_sideCard;
    MODERN_UI_SCROLL_AREA* m_sideArea;   ///< scrolled side menu (m_side)
    wxScrolledWindow*    m_side;
    wxScrolledWindow*    m_main;
    MODERN_UI_CARD*     m_recentCard;
    wxSizer*             m_recentContent;
    wxString             m_signature;
    wxTimer              m_timer;
};

#endif // MODERN_UI_HOME_H
