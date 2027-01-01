
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    ToolController.cpp
// Description: Map Editor mode controller abstract base class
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
#include "ToolController.h"
#include "MapEditor/Edit/Input.h"

using namespace slade;
using namespace mapeditor;
using namespace gl::draw2d;


// -----------------------------------------------------------------------------
//
// ToolController Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Destructor
// -----------------------------------------------------------------------------
ToolController::~ToolController() = default;

// -----------------------------------------------------------------------------
// Returns whether the selection should be shown while this tool is active
// -----------------------------------------------------------------------------
bool ToolController::showSelection()
{
	return true;
}

// -----------------------------------------------------------------------------
// Check if the controller can be activated.
// -----------------------------------------------------------------------------
bool ToolController::canActivate()
{
	return true;
}

// -----------------------------------------------------------------------------
// Activate the controller
// -----------------------------------------------------------------------------
void ToolController::activate()
{
	// Perform activation activities (default implementation does nothing)
}

// -----------------------------------------------------------------------------
// Deactivate the controller
// -----------------------------------------------------------------------------
void ToolController::deactivate()
{
	// Perform deactivation activities (default implementation does nothing)
}

// -----------------------------------------------------------------------------
// Return the associated tool overlay - or [nullptr] if there is none
// -----------------------------------------------------------------------------
ToolOverlay* ToolController::overlay() const
{
	// Default implementation does not provide an overlay
	return nullptr;
}

// -----------------------------------------------------------------------------
// Return true if the tool has an associated panel
// -----------------------------------------------------------------------------
bool ToolController::hasToolPanel() const
{
	// Default implementation does not provide a tool panel
	return false;
}

// -----------------------------------------------------------------------------
// Create the associated tool panel (caller will own) - or [nullptr] if none
// -----------------------------------------------------------------------------
wxWindow* ToolController::createToolPanel(wxWindow* parent)
{
	// Default implementation does not provide a tool panel
	return nullptr;
}

// -----------------------------------------------------------------------------
// Initialize the tool panel before it is shown
// -----------------------------------------------------------------------------
void ToolController::initToolPanel() const
{
	// Default implementation does nothing
}

// -----------------------------------------------------------------------------
// Apply the changes introduced
// -----------------------------------------------------------------------------
void ToolController::apply()
{
	// default implementation does nothing
}

// -----------------------------------------------------------------------------
// Provide additional lines for the feature context help.
// Return true if this tool provides its own accept/cancel help lines, or false
// if the default accept/cancel help lines should be used.
// -----------------------------------------------------------------------------
bool ToolController::populateFeatureHelp(vector<string>& help_lines)
{
	// Note that help lines for standard actions (apply, cancel) are added if
	// we return false here
	return false;
}

// -----------------------------------------------------------------------------
// Cancel the operation
// -----------------------------------------------------------------------------
void ToolController::cancel()
{
	// default implementation does nothing
}

// -----------------------------------------------------------------------------
// Handle mouse movement
// -----------------------------------------------------------------------------
bool ToolController::mouseMove(int new_x, int new_y)
{
	return false; // Do not skip this event
}

// -----------------------------------------------------------------------------
// Handle mouse button press (left/right only, rest is handled by key bindings)
// -----------------------------------------------------------------------------
bool ToolController::mouseDown(Input::MouseButton button, int x, int y, bool double_click)
{
	return false; // Do not skip this event
}

// -----------------------------------------------------------------------------
// Handle mouse button release (left/right only, rest is handled by key bindings)
// -----------------------------------------------------------------------------
bool ToolController::mouseUp(Input::MouseButton button)
{
	return false; // Do not skip this event
}

// -----------------------------------------------------------------------------
// Handle key press
// -----------------------------------------------------------------------------
bool ToolController::onKeyBindPress(string_view name)
{
	return false; // Do not skip this event
}

// -----------------------------------------------------------------------------
// Handle key release
// -----------------------------------------------------------------------------
bool ToolController::onKeyBindRelease(string_view name)
{
	return false; // Do not skip this event
}
