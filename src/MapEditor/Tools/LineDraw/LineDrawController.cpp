
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    LineDrawController.cpp
// Description: Controller for the line drawing tool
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
#include "LineDrawController.h"
#include "LineDrawOverlay.h"
#include "MapEditor/Edit/LineDraw.h"
#include "MapEditor/MapEditContext.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// LineDrawController Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// LineDrawController Constructor
// -----------------------------------------------------------------------------
LineDrawController::LineDrawController(MapEditContext& context) :
	ToolController(context),
	line_draw_(std::make_unique<LineDraw>(context)),
	overlay_(std::make_unique<gl::draw2d::LineDrawOverlay>(context, *line_draw_))
{
}

// -----------------------------------------------------------------------------
// LineDrawController Destructor
// -----------------------------------------------------------------------------
LineDrawController::~LineDrawController() {}

// -----------------------------------------------------------------------------
// Check if the controller can be activated
// -----------------------------------------------------------------------------
bool LineDrawController::canActivate()
{
	// Need to be in normal mouse state
	return context_->input().mouseState() == Input::MouseState::Normal;
}

// -----------------------------------------------------------------------------
// Activates the tool controller
// -----------------------------------------------------------------------------
void LineDrawController::activate()
{
	line_draw_->begin();
}

// -----------------------------------------------------------------------------
// Deactivates the tool controller
// -----------------------------------------------------------------------------
void LineDrawController::deactivate()
{
	line_draw_->end(false);
}

// -----------------------------------------------------------------------------
// Provides the tool overlay
// -----------------------------------------------------------------------------
gl::draw2d::ToolOverlay* LineDrawController::overlay() const
{
	return overlay_.get();
}

// -----------------------------------------------------------------------------
// Provide additional lines for the feature context help
// -----------------------------------------------------------------------------
bool LineDrawController::populateFeatureHelp(vector<string>& help_lines)
{
	help_lines.push_back("Left Click = Draw point");
	help_lines.push_back("Right Click = Undo previous point");
	help_lines.push_back("Shift = Snap to nearest vertex");

	return false;
}

// -----------------------------------------------------------------------------
// Apply the changes made by the tool
// -----------------------------------------------------------------------------
void LineDrawController::apply()
{
	line_draw_->end(true);
}

// -----------------------------------------------------------------------------
// Handle mouse button press (left/right only, rest is handled by key bindings)
// -----------------------------------------------------------------------------
bool LineDrawController::mouseDown(Input::MouseButton button, int x, int y, bool double_click)
{
	auto& input = context_->input();

	// Left click
	if (button == Input::MouseButton::Left)
	{
		// Snap point to nearest vertex if shift is held down
		bool nearest_vertex = false;
		if (input.shiftDown())
			nearest_vertex = true;

		// Add line drawing point
		if (line_draw_->addPoint(input.mouseDownPosMap(), nearest_vertex))
		{
			// If line drawing finished, revert to normal state
			input.setMouseState(Input::MouseState::Normal);
		}
	}

	// Right click, undo previous point
	if (button == Input::MouseButton::Right)
		line_draw_->removePoint();

	return true;
}
