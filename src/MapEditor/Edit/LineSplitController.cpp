
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    LineSplitController.cpp
// Description: Map Editor mode controller for line split mode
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
#include "LineSplitController.h"
#include "General/KeyBind.h"
#include "LineSplit.h"
#include "MapEditor/ItemSelection.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/Renderer/2D/LineSplitOverlay.h"

using namespace slade;
using namespace mapeditor;
using namespace gl::draw2d;


// -----------------------------------------------------------------------------
//
// LineSplitController Class Functions
//
// -----------------------------------------------------------------------------
LineSplitController::~LineSplitController() = default;

// -----------------------------------------------------------------------------
// LineSplitController constructor
// -----------------------------------------------------------------------------
LineSplitController::LineSplitController(MapEditContext& context) :
	context_(&context),
	overlay_(std::make_unique<gl::draw2d::LineSplitOverlay>(context))
{
}

// -----------------------------------------------------------------------------
// Check if the controller can be activated
// -----------------------------------------------------------------------------
bool LineSplitController::canActivate()
{
	// Check if at least one line is selected
	const ItemSelection& selection = context_->selection();

	if (selection.hilightedLine())
	{
		// We have at least a hilighted line
		return true;
	}

	for (const auto& item : selection)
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
void LineSplitController::activate()
{
	// Start the operation
	const ItemSelection&        selection = context_->selection();
	const std::vector<MapLine*> lines     = selection.selectedLines();

	if (lines.empty())
	{
		// Nothing selected to process -> do not enter line split mode
		return;
	}
	context_->lineSplit().activate(lines);
}

// -----------------------------------------------------------------------------
// Deactivate the controller
// -----------------------------------------------------------------------------
void LineSplitController::deactivate()
{
	// End the operation
	context_->lineSplit().deactivate();
}

// -----------------------------------------------------------------------------
// Provide the overlay
// -----------------------------------------------------------------------------
ToolOverlay* LineSplitController::overlay() const
{
	return overlay_.get();
}

// -----------------------------------------------------------------------------
// Provide key bind descriptions
// -----------------------------------------------------------------------------
void LineSplitController::populateFeatureHelp(std::vector<string>& help_lines)
{
	auto key_split_inc = KeyBind::bind("me2d_line_split_inc").keysAsString();
	auto key_split_dec = KeyBind::bind("me2d_line_split_dec").keysAsString();
	help_lines.push_back(fmt::format("{} = Increase split count", key_split_inc));
	help_lines.push_back(fmt::format("{} = Decrease split count", key_split_dec));
}

// -----------------------------------------------------------------------------
// Apply the splits
// -----------------------------------------------------------------------------
void LineSplitController::apply()
{
	// Apply the splits
	context_->beginUndoRecord("Split lines", true, true, false);
	context_->lineSplit().apply();
	context_->endUndoRecord();

	// Clear the selection as the selected lines have been changed by the split
	context_->selection().clear();
}

// -----------------------------------------------------------------------------
// Handle key press
// -----------------------------------------------------------------------------
bool LineSplitController::onKeyBindPress(string_view name)
{
	// Increase line split count
	if (name == "me2d_line_split_inc")
	{
		context_->lineSplit().changeSplits(1);
		return true;
	}

	// Decrease line split count
	else if (name == "me2d_line_split_dec")
	{
		context_->lineSplit().changeSplits(-1);
		return true;
	}

	return ToolController::onKeyBindPress(name);
}
