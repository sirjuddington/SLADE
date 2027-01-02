
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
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
#include "CurveToolController.h"
#include "CurveTool.h"
#include "CurveToolOverlay.h"
#include "CurveToolPanel.h"
#include "MapEditor/ItemSelection.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/MapEditor.h"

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
CurveToolController::CurveToolController(MapEditContext& context) :
	ToolController(context),
	curve_tool_(std::make_unique<CurveTool>(context)),
	view_(std::make_unique<gl::draw2d::CurveToolOverlay>(*this))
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
	// Need to be in lines mode with normal mouse state
	if (context_->editMode() != Mode::Lines || context_->input().mouseState() != Input::MouseState::Normal)
		return false;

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
void CurveToolController::activate()
{
	const auto& selection = context_->selection();
	const auto  lines     = selection.selectedLines();

	if (lines.empty())
	{
		// Nothing selected to process -> do not enter line split mode
		return;
	}

	curve_tool_->begin(lines);
	context_->forceRefreshRenderer(true, false);
}

// -----------------------------------------------------------------------------
// Deactivate the controller
// -----------------------------------------------------------------------------
void CurveToolController::deactivate()
{
	curve_tool_->cancel();
	context_->forceRefreshRenderer(true, false);
}

// -----------------------------------------------------------------------------
// Provide the overlay
// -----------------------------------------------------------------------------
gl::draw2d::ToolOverlay* CurveToolController::overlay() const
{
	return view_.get();
}

// -----------------------------------------------------------------------------
// Provide the tool panel
// -----------------------------------------------------------------------------
wxWindow* CurveToolController::createToolPanel(wxWindow* parent)
{
	return new CurveToolPanel(parent, this);
}

// -----------------------------------------------------------------------------
// Provide key bind descriptions
// -----------------------------------------------------------------------------
bool CurveToolController::populateFeatureHelp(vector<string>& help_lines)
{
	auto curve_flip     = KeyBind::bind("me2d_line_flip").keysAsString();
	auto key_split_inc  = KeyBind::bind("me2d_line_split_inc").keysAsString();
	auto key_split_dec  = KeyBind::bind("me2d_line_split_dec").keysAsString();
	auto curve_dist_inc = KeyBind::bind("me2d_curve_dist_inc").keysAsString();
	auto curve_dist_dec = KeyBind::bind("me2d_curve_dist_dec").keysAsString();
	help_lines.push_back(fmt::format("{} = Flip curve direction", curve_flip));
	help_lines.push_back(fmt::format("{} = Increase split count", key_split_inc));
	help_lines.push_back(fmt::format("{} = Decrease split count", key_split_dec));
	help_lines.push_back(fmt::format("{} = Increase curve distance", curve_dist_inc));
	help_lines.push_back(fmt::format("{} = Decrease curve distance", curve_dist_dec));

	return false;
}

// -----------------------------------------------------------------------------
// Apply the curve
// -----------------------------------------------------------------------------
void CurveToolController::apply()
{
	// Apply the splits
	context_->beginUndoRecord("Create curve from line", true, true, true);
	curve_tool_->apply();
	context_->endUndoRecord();

	// Clear the selection, as the previously selected lines have been removed
	context_->selection().clear();
	context_->forceRefreshRenderer(true, false);
}

// -----------------------------------------------------------------------------
// Handle key press
// -----------------------------------------------------------------------------
bool CurveToolController::onKeyBindPress(string_view name)
{
	// Flip curve direction
	if (name == "me2d_line_flip")
	{
		curve_tool_->flipDirection();
		signals_.config_changed();
		return true;
	}

	// Decrease line split count
	else if (name == "me2d_line_split_inc")
	{
		curve_tool_->changeSplits(1);
		signals_.config_changed();
		return true;
	}

	// Decrease line split count
	else if (name == "me2d_line_split_dec")
	{
		curve_tool_->changeSplits(-1);
		signals_.config_changed();
		return true;
	}

	// Increase curve distance
	else if (name == "me2d_curve_dist_inc")
	{
		curve_tool_->changeCurveDistance(context_->gridSize());
		signals_.config_changed();
		return true;
	}

	// Decrease curve distance
	else if (name == "me2d_curve_dist_dec")
	{
		curve_tool_->changeCurveDistance(-context_->gridSize());
		signals_.config_changed();
		return true;
	}

	return ToolController::onKeyBindPress(name);
}
