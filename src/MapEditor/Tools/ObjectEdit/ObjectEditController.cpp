
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    ObjectEditController.cpp
// Description: Controller for object edit map editor tool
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
#include "ObjectEditController.h"
#include "MapEditor/ItemSelection.h"
#include "MapEditor/MapEditContext.h"
#include "ObjectEdit.h"
#include "ObjectEditOverlay.h"
#include "ObjectEditPanel.h"
#include "OpenGL/LineBuffer.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// ObjectEditController Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// ObjectEditController class constructor
// -----------------------------------------------------------------------------
ObjectEditController::ObjectEditController(MapEditContext& context) :
	ToolController(context),
	object_edit_(std::make_unique<ObjectEdit>(context)),
	overlay_(std::make_unique<gl::draw2d::ObjectEditOverlay>(*this))
{
}

// -----------------------------------------------------------------------------
// ObjectEditController class destructor
// -----------------------------------------------------------------------------
ObjectEditController::~ObjectEditController() {}

// -----------------------------------------------------------------------------
// Checks if the controller can be activated
// -----------------------------------------------------------------------------
bool ObjectEditController::canActivate()
{
	// Need at least one highlighted or selected item
	return context_->selection().hasHilightOrSelection();
}

// -----------------------------------------------------------------------------
// Activates the tool controller
// -----------------------------------------------------------------------------
void ObjectEditController::activate()
{
	object_edit_->begin();
}

// -----------------------------------------------------------------------------
// Provides the tool overlay
// -----------------------------------------------------------------------------
gl::draw2d::ToolOverlay* ObjectEditController::overlay() const
{
	return overlay_.get();
}

// -----------------------------------------------------------------------------
// Provides the UI panel for the tool
// -----------------------------------------------------------------------------
wxWindow* ObjectEditController::createToolPanel(wxWindow* parent)
{
	panel_ = new ObjectEditPanel(parent, *this);
	return panel_;
}

// -----------------------------------------------------------------------------
// Initializes the tool panel before being shown
// -----------------------------------------------------------------------------
void ObjectEditController::initToolPanel() const
{
	panel_->init(&object_edit_->group());
}

// -----------------------------------------------------------------------------
// Provide key bind descriptions
// -----------------------------------------------------------------------------
bool ObjectEditController::populateFeatureHelp(vector<string>& help_lines)
{
	auto key_accept      = KeyBind::bind("map_edit_accept").keysAsString();
	auto key_cancel      = KeyBind::bind("map_edit_cancel").keysAsString();
	auto key_object_edit = KeyBind::bind("me2d_begin_object_edit").keysAsString();
	help_lines.push_back(fmt::format("{} = Accept", key_accept));
	help_lines.push_back(fmt::format("{}, {} = Cancel", key_cancel, key_object_edit));
	help_lines.push_back("Shift = Disable grid snapping");
	help_lines.push_back("Ctrl = Rotate");

	return true;
}

// -----------------------------------------------------------------------------
// Apply the changes made by the tool
// -----------------------------------------------------------------------------
void ObjectEditController::apply()
{
	object_edit_->end(true);
}

// -----------------------------------------------------------------------------
// Cancel the changes made by the tool
// -----------------------------------------------------------------------------
void ObjectEditController::cancel()
{
	object_edit_->end(false);
}

// -----------------------------------------------------------------------------
// Handle mouse movement while the tool is active
// -----------------------------------------------------------------------------
bool ObjectEditController::mouseMove(int new_x, int new_y)
{
	auto& input = context_->input();

	// Do dragging if left mouse is down
	if (input.mouseButtonDown(Input::MouseButton::Left) && object_edit_->state() != ObjectEdit::State::None)
	{
		auto& group = object_edit_->group();

		if (object_edit_->rotating())
		{
			// Rotate
			group.doRotate(input.mouseDownPosMap(), input.mousePosMap(), !input.shiftDown());
			panel_->update(&group, true);
		}
		else
		{
			// Get dragged offsets
			double xoff = input.mousePosMap().x - input.mouseDownPosMap().x;
			double yoff = input.mousePosMap().y - input.mouseDownPosMap().y;

			// Snap to grid if shift not held down
			if (!input.shiftDown())
			{
				xoff = context_->snapToGrid(xoff);
				yoff = context_->snapToGrid(yoff);
			}

			if (object_edit_->state() == ObjectEdit::State::Move)
			{
				// Move objects
				group.doMove(xoff, yoff);
				panel_->update(&group);
			}
			else
			{
				// Scale objects
				group.doScale(
					xoff,
					yoff,
					object_edit_->stateLeft(false),
					object_edit_->stateTop(false),
					object_edit_->stateRight(false),
					object_edit_->stateBottom(false));
				panel_->update(&group);
			}
		}
	}
	else
		object_edit_->determineState();

	return false;
}

// -----------------------------------------------------------------------------
// Handle mouse button release (left/right only, rest is handled by key bindings)
// -----------------------------------------------------------------------------
bool ObjectEditController::mouseUp(Input::MouseButton button)
{
	object_edit_->group().resetPositions();

	return true;
}

// -----------------------------------------------------------------------------
// Handle keybind press
// -----------------------------------------------------------------------------
bool ObjectEditController::onKeyBindPress(string_view name)
{
	if (name == "me2d_begin_object_edit")
		context_->input().cancelTool();

	return true;
}
