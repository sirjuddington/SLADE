
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    ShapeDrawController.cpp
// Description: Controller for the shape drawing tool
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
#include "ShapeDrawController.h"
#include "LineDrawOverlay.h"
#include "MapEditor/Edit/LineDraw.h"
#include "MapEditor/MapEditContext.h"
#include "ShapeDrawPanel.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// ShapeDrawController Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// ShapeDrawController Constructor
// -----------------------------------------------------------------------------
ShapeDrawController::ShapeDrawController(MapEditContext& context) :
	ToolController(context),
	line_draw_(std::make_unique<LineDraw>(context)),
	overlay_(std::make_unique<gl::draw2d::LineDrawOverlay>(context, *line_draw_))
{
}

// -----------------------------------------------------------------------------
// ShapeDrawController Destructor
// -----------------------------------------------------------------------------
ShapeDrawController::~ShapeDrawController() {}

// -----------------------------------------------------------------------------
// Check if the controller can be activated
// -----------------------------------------------------------------------------
bool ShapeDrawController::canActivate()
{
	// Need to be in normal mouse state
	return context_->input().mouseState() == Input::MouseState::Normal;
}

// -----------------------------------------------------------------------------
// Activates the tool controller
// -----------------------------------------------------------------------------
void ShapeDrawController::activate()
{
	line_draw_->begin(true);
}

// -----------------------------------------------------------------------------
// Deactivates the tool controller
// -----------------------------------------------------------------------------
void ShapeDrawController::deactivate()
{
	line_draw_->end(false);
}

// -----------------------------------------------------------------------------
// Provides the tool overlay
// -----------------------------------------------------------------------------
gl::draw2d::ToolOverlay* ShapeDrawController::overlay() const
{
	return overlay_.get();
}

// -----------------------------------------------------------------------------
// Create the associated tool panel (caller will own) - or [nullptr] if none
// -----------------------------------------------------------------------------
wxWindow* ShapeDrawController::createToolPanel(wxWindow* parent)
{
	return new ShapeDrawPanel(parent);
}

// -----------------------------------------------------------------------------
// Provide additional lines for the feature context help
// -----------------------------------------------------------------------------
bool ShapeDrawController::populateFeatureHelp(vector<string>& help_lines)
{
	help_lines.push_back("Left Click = Draw point");
	help_lines.push_back("Right Click = Undo previous point");

	return false;
}

// -----------------------------------------------------------------------------
// Apply the changes made by the tool
// -----------------------------------------------------------------------------
void ShapeDrawController::apply()
{
	line_draw_->end(true);
}

// -----------------------------------------------------------------------------
// Handle mouse movement while the tool is active
// -----------------------------------------------------------------------------
bool ShapeDrawController::mouseMove(int new_x, int new_y)
{
	if (line_draw_->state() == LineDraw::State::ShapeEdge)
		line_draw_->updateShape(context_->input().mousePosMap());

	return true;
}

// -----------------------------------------------------------------------------
// Handle mouse button press (left/right only, rest is handled by key bindings)
// -----------------------------------------------------------------------------
bool ShapeDrawController::mouseDown(Input::MouseButton button, int x, int y, bool double_click)
{
	auto& input = context_->input();

	// Left click
	if (button == Input::MouseButton::Left)
	{
		// Snap point to nearest vertex if shift is held down
		bool nearest_vertex = false;
		if (input.shiftDown())
			nearest_vertex = true;

		if (line_draw_->state() == LineDraw::State::ShapeOrigin)
		{
			// Set shape origin
			line_draw_->setShapeOrigin(input.mouseDownPosMap(), nearest_vertex);
			line_draw_->setState(LineDraw::State::ShapeEdge);
		}
		else
		{
			// Finish shape draw
			line_draw_->end(true);
			input.setMouseState(Input::MouseState::Normal);
		}
	}

	// Right click, revert to origin if drawing shape edge
	if (button == Input::MouseButton::Right && line_draw_->state() == LineDraw::State::ShapeEdge)
	{
		line_draw_->end(false);
		line_draw_->setState(LineDraw::State::ShapeOrigin);
	}

	return true;
}
