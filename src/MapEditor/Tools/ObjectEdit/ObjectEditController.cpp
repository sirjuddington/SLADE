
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
#include "MapEditor/Renderer/Renderer.h"
#include "ObjectEdit.h"
#include "ObjectEditOverlay.h"
#include "ObjectEditPanel.h"
#include "OpenGL/LineBuffer.h"
#include "OpenGL/View.h"
#include "UI/UI.h"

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
	// Need at least one highlighted or selected item and normal mouse state
	return context_->selection().hasHilightOrSelection() && context_->input().mouseState() == Input::MouseState::Normal;
}

// -----------------------------------------------------------------------------
// Activates the tool controller
// -----------------------------------------------------------------------------
void ObjectEditController::activate()
{
	object_edit_->begin();
}

// -----------------------------------------------------------------------------
// Deactivates the tool controller
// -----------------------------------------------------------------------------
void ObjectEditController::deactivate()
{
	object_edit_->end(false);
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
	return new ObjectEditPanel(parent, *this);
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
// Handle mouse movement while the tool is active
// -----------------------------------------------------------------------------
bool ObjectEditController::mouseMove(int new_x, int new_y)
{
	auto& input = context_->input();

	// Do dragging if left mouse is down
	if (input.mouseButtonDown(Input::MouseButton::Left) && state_ != State::None)
	{
		auto& group = object_edit_->group();

		if (rotating_)
		{
			// Rotate
			group.doRotate(input.mouseDownPosMap(), input.mousePosMap(), !input.shiftDown());
			signals_.config_changed();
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

			if (state_ == State::Move)
			{
				// Move objects
				group.doMove(xoff, yoff);
				signals_.config_changed();
			}
			else
			{
				// Scale objects
				group.doScale(xoff, yoff, stateLeft(false), stateTop(false), stateRight(false), stateBottom(false));
				signals_.config_changed();
			}
		}
	}
	else
		determineState();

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

// -----------------------------------------------------------------------------
// Determines the current object edit state depending on the mouse cursor
// position relative to the object edit bounding box
// -----------------------------------------------------------------------------
void ObjectEditController::determineState()
{
	// Get object edit bbox
	auto  bbox     = object_edit_->group().bbox();
	int   bbox_pad = 8;
	auto& view     = context_->renderer().view();
	int   left     = view.screenX(bbox.min.x) - bbox_pad;
	int   right    = view.screenX(bbox.max.x) + bbox_pad;
	int   top      = view.screenY(bbox.max.y) - bbox_pad;
	int   bottom   = view.screenY(bbox.min.y) + bbox_pad;
	rotating_      = context_->input().ctrlDown();

	// Check if mouse is outside the bbox
	auto mouse_pos = context_->input().mousePos();
	if (mouse_pos.x < left || mouse_pos.x > right || mouse_pos.y < top || mouse_pos.y > bottom)
	{
		// Outside bbox
		state_ = State::None;
		context_->setCursor(ui::MouseCursor::Normal);
		return;
	}

	// Left side
	if (mouse_pos.x < left + bbox_pad && bbox.width() > 0)
	{
		// Top left
		if (mouse_pos.y < top + bbox_pad && bbox.height() > 0)
		{
			state_ = State::TopLeft;
			context_->setCursor(rotating_ ? ui::MouseCursor::Cross : ui::MouseCursor::SizeNWSE);
		}

		// Bottom left
		else if (mouse_pos.y > bottom - bbox_pad && bbox.height() > 0)
		{
			state_ = State::BottomLeft;
			context_->setCursor(rotating_ ? ui::MouseCursor::Cross : ui::MouseCursor::SizeNESW);
		}

		// Left
		else if (!rotating_)
		{
			state_ = State::Left;
			context_->setCursor(ui::MouseCursor::SizeWE);
		}
	}

	// Right side
	else if (mouse_pos.x > right - bbox_pad && bbox.width() > 0)
	{
		// Top right
		if (mouse_pos.y < top + bbox_pad && bbox.height() > 0)
		{
			state_ = State::TopRight;
			context_->setCursor(rotating_ ? ui::MouseCursor::Cross : ui::MouseCursor::SizeNESW);
		}

		// Bottom right
		else if (mouse_pos.y > bottom - bbox_pad && bbox.height() > 0)
		{
			state_ = State::BottomRight;
			context_->setCursor(rotating_ ? ui::MouseCursor::Cross : ui::MouseCursor::SizeNWSE);
		}

		// Right
		else if (!rotating_)
		{
			state_ = State::Right;
			context_->setCursor(ui::MouseCursor::SizeWE);
		}
	}

	// Top
	else if (mouse_pos.y < top + bbox_pad && bbox.height() > 0 && !rotating_)
	{
		state_ = State::Top;
		context_->setCursor(ui::MouseCursor::SizeNS);
	}

	// Bottom
	else if (mouse_pos.y > bottom - bbox_pad && bbox.height() > 0 && !rotating_)
	{
		state_ = State::Bottom;
		context_->setCursor(ui::MouseCursor::SizeNS);
	}

	// Middle
	else
	{
		state_ = rotating_ ? State::None : State::Move;
		context_->setCursor(rotating_ ? ui::MouseCursor::Normal : ui::MouseCursor::Move);
	}
}
