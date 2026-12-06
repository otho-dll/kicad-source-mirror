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

/**
 * @file solidcraft_ribbon_layouts.cpp
 * Content of the ribbon of each workspace.  Actions are referenced by name (TOOL_ACTION::GetName())
 * because they are defined in the kifaces; unknown names are skipped.
 */

#include "solidcraft_ribbon.h"
#include "kicad_id.h"

#include <id.h>

#include <wx/defs.h>
#include <wx/translation.h>


/*
 * Home: every command of the project manager menus (they have no buttons on Home), but
 * cut/copy/paste, redraw and the recent projects (on the start page).
 */
static RIBBON_LAYOUT_DEF homeLayout()
{
    return {
        { _( "Project" ),
          { { "kicad.Control.newProject", _( "New" ) },
            { "kicad.Control.openProject", _( "Open" ) },
            { "common.Control.saveAs", _( "Save As" ) },
            { "kicad.Control.closeProject", _( "Close" ) } },
          { "kicad.Control.newFromRepository", "kicad.Control.openDemoProject",
            "kicad.Control.newJobs", "kicad.Control.openJobset",
            "kicad.Control.archiveProject", "kicad.Control.unarchiveProject",
            "kicad.Control.restoreLocalHistory", "kicad.Control.showLocalHistory",
            "kicad.Control.OpenProjectDirectory", "kicad.Control.openTextEditor" },
          { ID_IMPORT_ALTIUM_PROJECT, wxID_EXIT } },
        // The project editors are in the Workspace drop-down
        { _( "Tools" ),
          { { "kicad.Control.viewGerbers", _( "Gerbers" ) },
            { "kicad.Control.showCalculator", _( "Calculator" ) },
            { "kicad.Control.convertImage", _( "Image" ) },
            { "kicad.Control.editDrawingSheet", _( "Sheet" ) },
            { "kicad.Control.pluginContentManager", _( "Plugins" ) } },
          { "kicad.Control.editOtherSch", "kicad.Control.editOtherPCB" },
          { ID_EDIT_LOCAL_FILE_IN_TEXT_EDITOR } },
        { _( "Settings" ),
          { { "common.SuiteControl.openPreferences", _( "Preferences" ) },
            { "common.SuiteControl.configurePaths", _( "Paths" ) },
            { "common.SuiteControl.showSymbolLibTable", _( "Symbol Libs" ) },
            { "common.SuiteControl.showFootprintLibTable", _( "Footprint Libs" ) } },
          { "common.SuiteControl.showDesignBLockLibTable" },
          { ID_LANGUAGE_DEFAULT } },
        { _( "Help" ),
          { { "common.SuiteControl.help", _( "Help" ) },
            { "common.SuiteControl.gettingStarted", _( "Start" ) },
            { "common.SuiteControl.listHotKeys", _( "Hotkeys" ) } },
          { "common.SuiteControl.getInvolved", "common.SuiteControl.donate",
            "common.SuiteControl.reportBug", "common.SuiteControl.about" } },
    };
}


static RIBBON_LAYOUT_DEF schematicLayout()
{
    return {
        { _( "Draw" ),
          { { "eeschema.InteractiveDrawing.placeSymbol", _( "Symbol" ) },
            { "eeschema.InteractiveDrawing.placePowerSymbol", _( "Power" ) },
            { "eeschema.InteractiveDrawingLineWireBus.drawWires", _( "Wire" ) },
            { "eeschema.InteractiveDrawingLineWireBus.drawBuses", _( "Bus" ) },
            { "eeschema.InteractiveDrawing.placeLabel", _( "Label" ) },
            { "eeschema.InteractiveDrawing.placeGlobalLabel", _( "Global" ) },
            { "eeschema.InteractiveDrawing.placeNoConnect", _( "No Conn." ) },
            { "eeschema.InteractiveDrawing.drawSheet", _( "Sheet" ) } },
          { "eeschema.InteractiveDrawing.placeJunction",
            "eeschema.InteractiveDrawing.placeBusWireEntry",
            "eeschema.InteractiveDrawing.placeClassLabel",
            "eeschema.InteractiveDrawing.placeHierarchicalLabel",
            "eeschema.InteractiveDrawing.drawRuleArea",
            "eeschema.InteractiveDrawing.placeSheetPin",
            "eeschema.InteractiveDrawing.syncAllSheetsPins",
            "eeschema.InteractiveDrawing.drawSheetFromFile",
            "eeschema.InteractiveDrawing.placeSchematicText",
            "eeschema.InteractiveDrawing.drawTextBox",
            "eeschema.InteractiveDrawing.drawTable",
            "eeschema.InteractiveDrawing.drawRectangle",
            "eeschema.InteractiveDrawing.drawCircle",
            "eeschema.InteractiveDrawing.drawArc",
            "eeschema.InteractiveDrawing.drawBezier",
            "eeschema.InteractiveDrawingLineWireBus.drawLines",
            "eeschema.InteractiveDrawing.placeImage",
            "eeschema.InteractiveDrawing.placeDesignBlock",
            "eeschema.EditorControl.importGraphics" } },
        { _( "Edit" ),
          { { "common.Interactive.undo", _( "Undo" ) },
            { "common.Interactive.redo", _( "Redo" ) },
            { "eeschema.InteractiveEdit.rotateCCW", _( "Rotate" ) },
            { "eeschema.InteractiveEdit.mirrorV", _( "Mirror" ) },
            { "common.Interactive.deleteTool", _( "Delete" ) } },
          { "eeschema.InteractiveEdit.rotateCW", "eeschema.InteractiveEdit.mirrorH",
            "common.Interactive.cut", "common.Interactive.copy", "common.Interactive.paste",
            "common.Interactive.duplicate", "common.Interactive.selectAll",
            "common.Interactive.selectSetRect", "common.Interactive.selectSetLasso",
            "common.Interactive.group", "common.Interactive.ungroup",
            "common.Interactive.find", "common.Interactive.findAndReplace" } },
        { _( "Symbols & Annotation" ),
          { { "eeschema.EditorControl.annotate", _( "Annotate" ) },
            { "eeschema.EditorControl.editSymbolFields", _( "Fields" ) },
            { "eeschema.EditorControl.assignFootprints", _( "Footprints" ) },
            { "common.Control.showSymbolEditor", _( "Sym. Editor" ) } },
          { "eeschema.InteractiveEdit.updateSymbols", "eeschema.InteractiveEdit.changeSymbols",
            "eeschema.EditorControl.editSymbolLibraryLinks",
            "eeschema.EditorControl.editLibSymbolWithSymbolEditor",
            "eeschema.EditorControl.incrementAnnotations",
            "eeschema.EditorControl.annotateAutomatically",
            "eeschema.EditorControl.exportSymbolsToLibrary",
            "common.Control.showSymbolBrowser", "common.Control.showFootprintEditor" } },
        { _( "Inspect" ),
          { { "eeschema.InspectionTool.runERC", _( "ERC" ) },
            { "eeschema.EditorControl.showSimulator", _( "Simulator" ) },
            { "eeschema.EditorControl.highlightNetTool", _( "Highlight" ) } },
          { "eeschema.EditorControl.showERCErrors", "eeschema.EditorControl.showNetNavigator" } },
        { _( "Export" ),
          { { "eeschema.EditorControl.generateBOM", _( "BOM" ) },
            { "eeschema.EditorControl.exportNetlist", _( "Netlist" ) },
            { "common.Control.plot", _( "Plot" ) },
            { "common.Control.updatePcbFromSchematic", _( "Update PCB" ) } },
          { "common.Control.print", "common.Control.pageSettings",
            "eeschema.EditorControl.schematicSetup", "eeschema.EditorControl.showPcbNew" } },
        { _( "View" ),
          { { "common.Control.zoomFitScreen", _( "Fit" ) },
            { "eeschema.EditorTool.showHierarchy", _( "Hierarchy" ) },
            { "common.Control.showProperties", _( "Properties" ) } },
          { "common.Control.zoomFitObjects", "common.Control.zoomInCenter",
            "common.Control.zoomOutCenter", "common.Control.zoomTool",
            "common.Control.zoomRedraw", "eeschema.NavigateTool.back",
            "eeschema.NavigateTool.up", "eeschema.NavigateTool.forward",
            "eeschema.EditorControl.showHiddenPins",
            "eeschema.SchDesignBlockControl.showDesignBlockPanel" } },
    };
}


static RIBBON_LAYOUT_DEF pcbLayout()
{
    return {
        { _( "Place" ),
          { { "pcbnew.EditorControl.placeFootprint", _( "Footprint" ) },
            { "pcbnew.InteractiveDrawing.via", _( "Via" ) },
            { "pcbnew.InteractiveDrawing.text", _( "Text" ) },
            { "pcbnew.InteractiveDrawing.line", _( "Line" ) },
            { "pcbnew.InteractiveDrawing.alignedDimension", _( "Dimension" ) } },
          { "pcbnew.InteractiveDrawing.arc", "pcbnew.InteractiveDrawing.rectangle",
            "pcbnew.InteractiveDrawing.circle", "pcbnew.InteractiveDrawing.graphicPolygon",
            "pcbnew.InteractiveDrawing.bezier", "pcbnew.InteractiveDrawing.textbox",
            "pcbnew.InteractiveDrawing.drawTable", "pcbnew.InteractiveDrawing.orthogonalDimension",
            "pcbnew.InteractiveDrawing.centerDimension",
            "pcbnew.InteractiveDrawing.radialDimension", "pcbnew.InteractiveDrawing.leader",
            "pcbnew.InteractiveDrawing.placeReferenceImage", "pcbnew.InteractiveDrawing.barcode",
            "pcbnew.InteractiveDrawing.placePoint", "pcbnew.InteractiveDrawing.placeDesignBlock" } },
        { _( "Route" ),
          { { "pcbnew.InteractiveRouter.SingleTrack", _( "Track" ) },
            { "pcbnew.InteractiveRouter.DiffPair", _( "Diff Pair" ) },
            { "pcbnew.LengthTuner.TuneSingleTrack", _( "Tune" ) } },
          { "pcbnew.LengthTuner.TuneDiffPair", "pcbnew.LengthTuner.TuneDiffPairSkew",
            "pcbnew.InteractiveRouter.SettingsDialog", "pcbnew.InteractiveRouter.DiffPairDialog",
            "pcbnew.InteractiveRouter.Autoroute", "pcbnew.GlobalEdit.editTracksAndVias",
            "pcbnew.GlobalEdit.editTeardrops", "pcbnew.GlobalEdit.cleanupTracksAndVias" } },
        { _( "Zones" ),
          { { "pcbnew.InteractiveDrawing.zone", _( "Zone" ) },
            { "pcbnew.InteractiveDrawing.ruleArea", _( "Rule Area" ) },
            { "pcbnew.ZoneFiller.zoneFillAll", _( "Fill All" ) } },
          { "pcbnew.InteractiveDrawing.zoneCutout", "pcbnew.ZoneFiller.zoneFill",
            "pcbnew.ZoneFiller.zoneUnfill", "pcbnew.ZoneFiller.zoneUnfillAll" } },
        { _( "Edit" ),
          { { "common.Interactive.undo", _( "Undo" ) },
            { "common.Interactive.redo", _( "Redo" ) },
            { "pcbnew.InteractiveEdit.rotateCcw", _( "Rotate" ) },
            { "pcbnew.InteractiveEdit.flip", _( "Flip" ) },
            { "common.Interactive.deleteTool", _( "Delete" ) } },
          { "pcbnew.InteractiveEdit.rotateCw", "pcbnew.InteractiveEdit.mirrorHoriontally",
            "pcbnew.InteractiveEdit.mirrorVertically", "pcbnew.InteractiveMove.move",
            "pcbnew.InteractiveEdit.moveExact", "pcbnew.Array.createArray",
            "common.Interactive.cut", "common.Interactive.copy", "common.Interactive.paste",
            "common.Interactive.duplicate", "common.Interactive.selectAll",
            "common.Interactive.group", "common.Interactive.ungroup", "common.Interactive.find",
            "pcbnew.GlobalEdit.updateFootprints", "pcbnew.GlobalEdit.changeFootprints",
            "pcbnew.GlobalEdit.swapLayers", "pcbnew.GlobalEdit.globalDeletions",
            "pcbnew.GlobalEdit.cleanupGraphics" } },
        { _( "Inspect" ),
          { { "pcbnew.DRCTool.runDRC", _( "DRC" ) },
            { "common.Interactive.measureTool", _( "Measure" ) },
            { "pcbnew.InspectionTool.InspectClearance", _( "Clearance" ) } },
          { "pcbnew.InspectionTool.InspectConstraints", "pcbnew.InspectionTool.ShowBoardStatistics",
            "pcbnew.EditorControl.highlightNet", "pcbnew.Control.showNetInspector",
            "pcbnew.Control.repairBoard" } },
        { _( "Fabrication" ),
          { { "pcbnew.EditorControl.generateGerbers", _( "Gerbers" ) },
            { "pcbnew.EditorControl.generateDrillFiles", _( "Drill" ) },
            { "pcbnew.EditorControl.generatePosFile", _( "Positions" ) },
            { "pcbnew.EditorControl.exportSTEP", _( "STEP" ) } },
          { "pcbnew.EditorControl.generateBOM", "pcbnew.EditorControl.generateIPC2581File",
            "pcbnew.EditorControl.generateODBPPFile", "pcbnew.EditorControl.generateD356File",
            "pcbnew.EditorControl.exportVRML", "common.Control.plot", "common.Control.print",
            "pcbnew.EditorControl.boardSetup", "common.Control.updatePcbFromSchematic",
            "common.Control.updateSchematicFromPCB" } },
        { _( "View" ),
          { { "common.Control.zoomFitScreen", _( "Fit" ) },
            { "common.Control.show3DViewer", _( "3D" ) },
            { "pcbnew.Control.showLayersManager", _( "Layers" ) },
            { "common.Control.showProperties", _( "Properties" ) } },
          { "common.Control.zoomFitObjects", "common.Control.zoomInCenter",
            "common.Control.zoomOutCenter", "common.Control.zoomTool",
            "common.Control.zoomRedraw", "pcbnew.Control.showRatsnest",
            "pcbnew.Control.ratsnestLineMode", "pcbnew.Control.trackDisplayMode",
            "pcbnew.Control.zoneDisplayToggle", "pcbnew.Control.flipBoard",
            "common.Control.highContrastMode", "pcbnew.PcbDesignBlockControl.showDesignBlockPanel" } },
    };
}


static RIBBON_LAYOUT_DEF symbolEditorLayout()
{
    return {
        { _( "Symbol" ),
          { { "eeschema.SymbolLibraryControl.newSymbol", _( "New" ) },
            { "common.Control.save", _( "Save" ) },
            { "eeschema.InteractiveEdit.symbolProperties", _( "Properties" ) },
            { "eeschema.InteractiveEdit.pinTable", _( "Pin Table" ) } },
          { "common.Control.saveAll", "eeschema.SymbolLibraryControl.saveSymbolAs",
            "eeschema.SymbolLibraryControl.saveSymbolCopyAs",
            "eeschema.SymbolLibraryControl.importSymbol",
            "eeschema.SymbolLibraryControl.exportSymbol",
            "eeschema.SymbolLibraryControl.exportSymbolAsSVG", "common.Control.showDatasheet" } },
        { _( "Draw" ),
          { { "eeschema.SymbolDrawing.placeSymbolPin", _( "Pin" ) },
            { "eeschema.SymbolDrawing.placeSymbolText", _( "Text" ) },
            { "eeschema.InteractiveDrawing.drawRectangle", _( "Rectangle" ) },
            { "eeschema.InteractiveDrawing.drawCircle", _( "Circle" ) },
            { "eeschema.SymbolDrawing.drawSymbolLines", _( "Lines" ) } },
          { "eeschema.SymbolDrawing.drawSymbolTextBox", "eeschema.InteractiveDrawing.drawArc",
            "eeschema.InteractiveDrawing.drawBezier", "eeschema.SymbolDrawing.drawSymbolPolygon",
            "eeschema.SymbolDrawing.placeSymbolAnchor" } },
        { _( "Edit" ),
          { { "common.Interactive.undo", _( "Undo" ) },
            { "common.Interactive.redo", _( "Redo" ) },
            { "eeschema.InteractiveEdit.rotateCCW", _( "Rotate" ) },
            { "eeschema.InteractiveEdit.mirrorV", _( "Mirror" ) },
            { "common.Interactive.deleteTool", _( "Delete" ) } },
          { "eeschema.InteractiveEdit.rotateCW", "eeschema.InteractiveEdit.mirrorH",
            "common.Interactive.cut", "common.Interactive.copy", "common.Interactive.paste",
            "common.Interactive.duplicate", "common.Interactive.selectAll",
            "common.Interactive.find", "common.Interactive.findAndReplace" } },
        { _( "Inspect" ),
          { { "eeschema.InspectionTool.checkSymbol", _( "Check" ) } },
          { "eeschema.SymbolLibraryControl.showElectricalTypes",
            "eeschema.SymbolLibraryControl.showPinNumbers" } },
        { _( "View" ),
          { { "common.Control.zoomFitScreen", _( "Fit" ) },
            { "common.Control.showProperties", _( "Properties" ) } },
          { "common.Control.zoomInCenter", "common.Control.zoomOutCenter",
            "common.Control.zoomTool", "common.Control.zoomRedraw" } },
    };
}


static RIBBON_LAYOUT_DEF footprintEditorLayout()
{
    return {
        { _( "Footprint" ),
          { { "pcbnew.ModuleEditor.newFootprint", _( "New" ) },
            { "common.Control.save", _( "Save" ) },
            { "pcbnew.ModuleEditor.footprintProperties", _( "Properties" ) },
            { "pcbnew.ModuleEditor.padTable", _( "Pad Table" ) } },
          { "pcbnew.ModuleEditor.createFootprint", "pcbnew.ModuleEditor.importFootprint",
            "pcbnew.ModuleEditor.exportFootprint", "pcbnew.ModuleEditor.loadFootprintFromBoard",
            "pcbnew.ModuleEditor.saveFootprintToBoard", "pcbnew.PadTool.defaultPadProperties",
            "common.Control.showDatasheet" } },
        { _( "Place" ),
          { { "pcbnew.PadTool.placePad", _( "Pad" ) },
            { "pcbnew.InteractiveDrawing.line", _( "Line" ) },
            { "pcbnew.InteractiveDrawing.rectangle", _( "Rectangle" ) },
            { "pcbnew.InteractiveDrawing.circle", _( "Circle" ) },
            { "pcbnew.InteractiveDrawing.text", _( "Text" ) } },
          { "pcbnew.InteractiveDrawing.arc", "pcbnew.InteractiveDrawing.graphicPolygon",
            "pcbnew.InteractiveDrawing.bezier", "pcbnew.InteractiveDrawing.textbox",
            "pcbnew.InteractiveDrawing.drawTable", "pcbnew.InteractiveDrawing.ruleArea",
            "pcbnew.InteractiveDrawing.alignedDimension",
            "pcbnew.InteractiveDrawing.orthogonalDimension",
            "pcbnew.InteractiveDrawing.centerDimension",
            "pcbnew.InteractiveDrawing.radialDimension", "pcbnew.InteractiveDrawing.leader",
            "pcbnew.InteractiveDrawing.placeReferenceImage", "pcbnew.InteractiveDrawing.placePoint",
            "pcbnew.InteractiveDrawing.setAnchor", "common.Control.gridSetOrigin" } },
        { _( "Edit" ),
          { { "common.Interactive.undo", _( "Undo" ) },
            { "common.Interactive.redo", _( "Redo" ) },
            { "pcbnew.InteractiveEdit.rotateCcw", _( "Rotate" ) },
            { "pcbnew.InteractiveEdit.mirrorHoriontally", _( "Mirror" ) },
            { "common.Interactive.deleteTool", _( "Delete" ) } },
          { "pcbnew.InteractiveEdit.rotateCw", "pcbnew.InteractiveEdit.mirrorVertically",
            "pcbnew.InteractiveMove.move", "pcbnew.InteractiveEdit.moveExact",
            "pcbnew.Array.createArray", "pcbnew.PadTool.enumeratePads",
            "common.Interactive.cut", "common.Interactive.copy", "common.Interactive.paste",
            "common.Interactive.duplicate", "common.Interactive.selectAll",
            "common.Interactive.group", "common.Interactive.ungroup" } },
        { _( "Inspect" ),
          { { "pcbnew.ModuleEditor.checkFootprint", _( "Check" ) },
            { "common.Interactive.measureTool", _( "Measure" ) } },
          { "pcbnew.ModuleEditor.repairFootprint", "pcbnew.GlobalEdit.cleanupGraphics" } },
        { _( "View" ),
          { { "common.Control.zoomFitScreen", _( "Fit" ) },
            { "common.Control.show3DViewer", _( "3D" ) },
            { "pcbnew.Control.showLayersManager", _( "Layers" ) },
            { "common.Control.showProperties", _( "Properties" ) } },
          { "common.Control.zoomInCenter", "common.Control.zoomOutCenter",
            "common.Control.zoomTool", "common.Control.zoomRedraw",
            "pcbnew.Control.showPadNumbers", "common.Control.highContrastMode" } },
    };
}


static RIBBON_LAYOUT_DEF viewer3DLayout()
{
    return {
        { _( "View" ),
          { { "3DViewer.Control.homeView", _( "Home" ) },
            { "3DViewer.Control.viewTop", _( "Top" ) },
            { "3DViewer.Control.viewBottom", _( "Bottom" ) },
            { "3DViewer.Control.viewFront", _( "Front" ) },
            { "3DViewer.Control.viewBack", _( "Back" ) },
            { "3DViewer.Control.viewLeft", _( "Left" ) },
            { "3DViewer.Control.viewRight", _( "Right" ) } },
          { "3DViewer.Control.flipView", "common.Control.zoomFitScreen",
            "common.Control.zoomInCenter", "common.Control.zoomOutCenter" } },
        { _( "Rotate" ),
          { { "3DViewer.Control.rotateXclockwise", _( "X" ) },
            { "3DViewer.Control.rotateYclockwise", _( "Y" ) },
            { "3DViewer.Control.rotateZclockwise", _( "Z" ) } },
          { "3DViewer.Control.rotateXcounterclockwise", "3DViewer.Control.rotateYcounterclockwise",
            "3DViewer.Control.rotateZcounterclockwise" } },
        { _( "Display" ),
          { { "3DViewer.Control.toggleOrtho", _( "Ortho" ) },
            { "3DViewer.Control.toggleRaytacing", _( "Raytrace" ) },
            { "3DViewer.Control.showLayersManager", _( "Appearance" ) } },
          { "3DViewer.Control.showBoundingBoxes", "3DViewer.Control.show1mmGrid",
            "3DViewer.Control.show2_5mmGrid", "3DViewer.Control.show5mmGrid",
            "3DViewer.Control.show10mmGrid" } },
        { _( "Export" ),
          { { "3DViewer.Control.exportImage", _( "Image" ) },
            { "3DViewer.Control.copyToClipboard", _( "Copy" ) } },
          {} },
    };
}


const RIBBON_LAYOUT_DEF* GetRibbonLayout( FRAME_T aFrameType )
{
    // Built on first use, after the translations are loaded
    static const RIBBON_LAYOUT_DEF s_home = homeLayout();
    static const RIBBON_LAYOUT_DEF s_schematic = schematicLayout();
    static const RIBBON_LAYOUT_DEF s_pcb = pcbLayout();
    static const RIBBON_LAYOUT_DEF s_symbolEditor = symbolEditorLayout();
    static const RIBBON_LAYOUT_DEF s_footprintEditor = footprintEditorLayout();
    static const RIBBON_LAYOUT_DEF s_viewer3D = viewer3DLayout();

    switch( aFrameType )
    {
    case KICAD_MAIN_FRAME_T:      return &s_home;
    case FRAME_SCH:               return &s_schematic;
    case FRAME_PCB_EDITOR:        return &s_pcb;
    case FRAME_SCH_SYMBOL_EDITOR: return &s_symbolEditor;
    case FRAME_FOOTPRINT_EDITOR:  return &s_footprintEditor;
    case FRAME_PCB_DISPLAY3D:     return &s_viewer3D;
    default:                      return nullptr;
    }
}


/*
 * Navigation bars: the actions of the left (view) toolbars of the editors, which are hidden in
 * the single-window UI, as dropdown buttons (one per group).
 */

static RIBBON_GROUP_DEF navGroup( const wxString& aName, std::vector<std::string> aActions,
                                  int aControlId = 0, bool aShowChecked = false )
{
    RIBBON_GROUP_DEF group;
    group.name = aName;
    group.controlId = aControlId;
    group.showChecked = aShowChecked;

    for( const std::string& action : aActions )
        group.items.push_back( { action, wxEmptyString } );

    return group;
}


static std::vector<RIBBON_GROUP_DEF> navCommon( bool aGridOrigin )
{
    std::vector<std::string> grid = { "common.Control.toggleGrid", "common.Control.editGrids" };

    if( aGridOrigin )
        grid.push_back( "common.Control.editGridOrigin" );

    grid.push_back( "common.Control.toggleGridOverrides" );

    if( aGridOrigin )
        grid.push_back( "common.Control.togglePolarCoords" );

    return {
        navGroup( _( "Zoom to Fit" ), { "common.Control.zoomFitScreen" } ),
        navGroup( _( "Zoom" ), { "common.Control.zoomTool", "common.Control.zoomInCenter",
                                 "common.Control.zoomOutCenter", "common.Control.zoomFitObjects" },
                  ID_ON_ZOOM_SELECT ),
        navGroup( _( "Grid" ), grid, ID_ON_GRID_SELECT ),
        navGroup( _( "Units" ), { "common.Control.metricUnits", "common.Control.mils",
                                  "common.Control.imperialUnits" }, 0, true ),
        navGroup( _( "Cursor" ), { "common.Control.cursorSmallCrosshairs",
                                   "common.Control.cursorFullCrosshairs",
                                   "common.Control.cursor45Crosshairs" }, 0, true ),
    };
}


static RIBBON_LAYOUT_DEF navLayout( std::vector<RIBBON_GROUP_DEF> aCommon,
                                    std::vector<RIBBON_GROUP_DEF> aOwn )
{
    aCommon.insert( aCommon.end(), aOwn.begin(), aOwn.end() );
    return aCommon;
}


const RIBBON_LAYOUT_DEF* GetViewBarLayout( FRAME_T aFrameType )
{
    static const RIBBON_LAYOUT_DEF s_schematic = navLayout( navCommon( false ), {
        navGroup( _( "Line Mode" ), { "eeschema.EditorControl.lineModeFree",
                                      "eeschema.EditorControl.lineModeOrthonal",
                                      "eeschema.EditorControl.lineMode45" }, 0, true ),
        navGroup( _( "Display" ), { "eeschema.EditorControl.showHiddenPins",
                                    "eeschema.EditorControl.annotateAutomatically",
                                    "common.Interactive.selectSetRect",
                                    "common.Interactive.selectSetLasso" } ),
        navGroup( _( "Panels" ), { "eeschema.EditorTool.showHierarchy",
                                   "common.Control.showProperties" } ),
    } );

    static const RIBBON_LAYOUT_DEF s_pcb = navLayout( navCommon( true ), {
        navGroup( _( "Line Mode" ), { "pcbnew.EditorControl.lineModeFree",
                                      "pcbnew.EditorControl.lineModeOrthonal",
                                      "pcbnew.EditorControl.lineMode45" }, 0, true ),
        navGroup( _( "Display" ), { "pcbnew.Control.showRatsnest", "pcbnew.Control.ratsnestLineMode",
                                    "common.Control.highContrastMode",
                                    "pcbnew.EditorControl.toggleNetHighlight",
                                    "pcbnew.Control.zoneDisplayEnable",
                                    "pcbnew.Control.zoneDisplayDisable",
                                    "pcbnew.Control.zoneDisplayOutlines",
                                    "pcbnew.Control.padDisplayMode", "pcbnew.Control.viaDisplayMode",
                                    "pcbnew.Control.trackDisplayMode" } ),
        navGroup( _( "Panels" ), { "pcbnew.Control.showLayersManager",
                                   "common.Control.showProperties" } ),
    } );

    static const RIBBON_LAYOUT_DEF s_symbolEditor = navLayout( navCommon( false ), {
        navGroup( _( "Display" ), { "eeschema.SymbolLibraryControl.showElectricalTypes",
                                    "eeschema.SymbolLibraryControl.showHiddenPins",
                                    "eeschema.SymbolLibraryControl.showHiddenFields",
                                    "eeschema.EditorControl.togglePinAltIcons" } ),
        navGroup( _( "Panels" ), { "common.Control.showLibraryTree",
                                   "common.Control.showProperties" } ),
    } );

    static const RIBBON_LAYOUT_DEF s_footprintEditor = navLayout( navCommon( true ), {
        navGroup( _( "Line Mode" ), { "pcbnew.EditorControl.lineModeFree",
                                      "pcbnew.EditorControl.lineModeOrthonal",
                                      "pcbnew.EditorControl.lineMode45" }, 0, true ),
        navGroup( _( "Display" ), { "pcbnew.Control.padDisplayMode", "pcbnew.Control.graphicOutlines",
                                    "pcbnew.Control.textOutlines",
                                    "common.Control.highContrastMode" } ),
        navGroup( _( "Panels" ), { "common.Control.showLibraryTree",
                                   "pcbnew.Control.showLayersManager",
                                   "common.Control.showProperties" } ),
    } );

    switch( aFrameType )
    {
    case FRAME_SCH:               return &s_schematic;
    case FRAME_PCB_EDITOR:        return &s_pcb;
    case FRAME_SCH_SYMBOL_EDITOR: return &s_symbolEditor;
    case FRAME_FOOTPRINT_EDITOR:  return &s_footprintEditor;
    default:                      return nullptr;
    }
}


const RIBBON_LAYOUT_DEF* GetQuickBarLayout( FRAME_T aFrameType )
{
    static const RIBBON_LAYOUT_DEF s_quick = {
        navGroup( wxEmptyString, { "common.Control.save", "common.Interactive.undo",
                                   "common.Interactive.redo" } ),
    };

    // The project manager has none of these
    return aFrameType == KICAD_MAIN_FRAME_T ? nullptr : &s_quick;
}
