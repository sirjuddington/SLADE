
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    CurveToolController.cpp
// Description: Map Editor mode controller for the curve tool
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
// more details.
//
// You should have received a copy of the GNU General Public License along with
// this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA  02110 - 1301, USA.
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
//
// Includes
//
// -----------------------------------------------------------------------------
#include "Main.h"
#include "CurveTool.h"
#include "CurveToolController.h"
#include "MapEditor/ItemSelection.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/MapEditor.h"
#include "MapEditor/Renderer/2D/CurveToolOverlay.h"
#include "MapEditor/UI/MapEditorWindow.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// CurveToolController Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// CurveToolController constructor
// -----------------------------------------------------------------------------
CurveToolController::CurveToolController(MapEditContext &context):
	context_(&context),
	view_(std::make_unique<gl::draw2d::CurveToolOverlay>(context))
{
}

// -----------------------------------------------------------------------------
// CurveToolController destuctor
// -----------------------------------------------------------------------------
CurveToolController::~CurveToolController() = default;

// -----------------------------------------------------------------------------
// Check if the controller can be activated
// -----------------------------------------------------------------------------
bool CurveToolController::canActivate()
{
	// Check if at least one line is selected
	const ItemSelection &selection = context_->selection();

	if (selection.hilightedLine())
	{
		// We have at least a hilighted line
		return true;
	}

	for (const auto &item: selection)
	{
		if (item.type == ItemType::Line)
			// We have at least one line selected
			return true;
	}

	// No lines in the selection
	return false;
}

// -----------------------------------------------------------------------------
// Activate the controller
// -----------------------------------------------------------------------------
void CurveToolController::activate()
{
	const ItemSelection &selection = context_->selection();
	const std::vector<MapLine*> lines = selection.selectedLines();

	if (lines.empty()) {
		// Nothing selected to process -> do not enter line split mode
		return;
	}
	
	context_->curveTool().begin(lines);
	
	// Show settings panel
	mapeditor::window()->showCurveToolPanel(true);
}

// -----------------------------------------------------------------------------
// Deactivate the controller
// -----------------------------------------------------------------------------
void CurveToolController::deactivate()
{
	mapeditor::window()->showCurveToolPanel(false);
}

// -----------------------------------------------------------------------------
// Provide the overlay
// -----------------------------------------------------------------------------
gl::draw2d::ToolOverlay* CurveToolController::overlay()
{
	return view_.get();
}

// -----------------------------------------------------------------------------
// Apply the splits
// -----------------------------------------------------------------------------
void CurveToolController::apply()
{
	// Apply the splits
	context_->beginUndoRecord("Create curve from line", true, true, true);
	context_->curveTool().apply();
	context_->endUndoRecord();

	// Clear the selection, as the previously selected lines have been removed
	context_->selection().clear();
}

// -----------------------------------------------------------------------------
// Cancel the operation
// -----------------------------------------------------------------------------
void CurveToolController::cancel()
{
	// Cancel the operation
	context_->curveTool().cancel();
}
