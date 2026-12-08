
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         https://slade.mancubus.net
// Filename:    MapCanvas.cpp
// Description: MapCanvas class, the OpenGL canvas widget that the 2d/3d map
//              view is drawn on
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
#include "MapCanvas.h"
#include "App.h"
#include "General/ColourConfiguration.h"
#include "Geometry/Geometry.h"
#include "MapEditor/Edit/Input.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/MapEditor.h"
#include "MapEditor/Renderer/Overlays/MCOverlay.h"
#include "MapEditor/Renderer/Renderer.h"
#include "MapEditor/SectorBuilder.h"
#include "OpenGL/Camera.h"
#include "SLADEMap/MapObject/MapLine.h"
#include "SLADEMap/MapObject/MapSector.h"
#include "SLADEMap/MapObjectList/LineList.h"
#include "SLADEMap/SLADEMap.h"
#include "UI/UI.h"
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
CVAR(Int, map_maxfps_bg, 30, CVar::Flag::Save)
CVAR(Int, map_maxfps_fg, 0, CVar::Flag::Save)
CVAR(Bool, map_focus_click, false, CVar::Flag::Save)


// -----------------------------------------------------------------------------
//
// External Variables
//
// -----------------------------------------------------------------------------
EXTERN_CVAR(Int, map3d_mlook_type)


// -----------------------------------------------------------------------------
//
// Functions
//
// -----------------------------------------------------------------------------
namespace
{
// -----------------------------------------------------------------------------
// Returns the number of milliseconds per frame for a given [fps] value
// -----------------------------------------------------------------------------
int fpsToMs(int fps)
{
	return fps > 0 ? 1000 / fps : 1;
}

// -----------------------------------------------------------------------------
// Returns the squared distance between two points
// -----------------------------------------------------------------------------
int distSquared(const Vec2i& a, const Vec2i& b)
{
	return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

// -----------------------------------------------------------------------------
// Wraps a coordinate [p] to the opposite side of an extent [extent] if it is
// near the edge of the extent, with a margin of 1/8th the extent (or 8 pixels,
// whichever is greater)
// -----------------------------------------------------------------------------
int wrapCoord(int p, int extent)
{
	const int margin = std::max(extent / 8, 8);
	if (p < margin)
		return extent - 2 * margin;
	if (p > extent - margin)
		return 2 * margin;
	return p;
}
} // namespace


// -----------------------------------------------------------------------------
//
// MapCanvas Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// MapCanvas class constructor
// -----------------------------------------------------------------------------
MapCanvas::MapCanvas(wxWindow* parent, MapEditContext* context) :
	GLCanvas{ parent },
	context_{ context },
	sf_clock_{ new sf::Clock },
	timer_{ this }
{
	// Init variables
	context_->setCanvas(this);

	// Bind Events
	Bind(wxEVT_SIZE, &MapCanvas::onSize, this);
	Bind(wxEVT_KEY_DOWN, &MapCanvas::onKeyDown, this);
	Bind(wxEVT_KEY_UP, &MapCanvas::onKeyUp, this);
	Bind(wxEVT_LEFT_DOWN, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_LEFT_DCLICK, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_RIGHT_DOWN, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_MIDDLE_DOWN, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_AUX1_DOWN, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_AUX2_DOWN, &MapCanvas::onMouseDown, this);
	Bind(wxEVT_LEFT_UP, &MapCanvas::onMouseUp, this);
	Bind(wxEVT_RIGHT_UP, &MapCanvas::onMouseUp, this);
	Bind(wxEVT_MIDDLE_UP, &MapCanvas::onMouseUp, this);
	Bind(wxEVT_AUX1_UP, &MapCanvas::onMouseUp, this);
	Bind(wxEVT_AUX2_UP, &MapCanvas::onMouseUp, this);
	Bind(wxEVT_MOTION, &MapCanvas::onMouseMotion, this);
	Bind(wxEVT_MOUSEWHEEL, &MapCanvas::onMouseWheel, this);
	Bind(wxEVT_LEAVE_WINDOW, &MapCanvas::onMouseLeave, this);
	Bind(wxEVT_ENTER_WINDOW, &MapCanvas::onMouseEnter, this);
	Bind(wxEVT_SET_FOCUS, &MapCanvas::onFocus, this);
	Bind(wxEVT_KILL_FOCUS, &MapCanvas::onFocus, this);
	timer_.Bind(wxEVT_TIMER, &MapCanvas::onRefreshTimer, this);
	Bind(wxEVT_IDLE, &MapCanvas::onIdle, this);

	// Pause timer when canvas is hidden
	Bind(
		wxEVT_SHOW,
		[this](wxShowEvent& e)
		{
			if (IsBeingDeleted())
				return;

			if (e.IsShown())
				timer_.Start(1);
			else
				timer_.Stop();
			e.Skip();
		});
}

// -----------------------------------------------------------------------------
// Draw the current map (2d or 3d) and any overlays etc
// -----------------------------------------------------------------------------
void MapCanvas::draw()
{
	setBackground(BGStyle::Colour, ccfg::colour(ccfg::MapEditor::Background));

	context_->renderer().setUIScale(GetDPIScaleFactor());
	context_->renderer().draw(HasFocus());
}

// -----------------------------------------------------------------------------
// Moves the mouse cursor to [pos] (in logical client coordinates) and updates
// the input system's mouse position (in physical pixels) accordingly
// -----------------------------------------------------------------------------
void MapCanvas::warpMouse(const Vec2i& pos)
{
	// Remember the old position so stale pointer readings (GTK warps are
	// asynchronous) can be detected until the warp takes effect
	const auto from  = ScreenToClient(wxGetMousePosition());
	mouse_warp_from_ = { from.x, from.y };
	mouse_look_last_ = pos;
	mouse_warp_wait_ = (from.x == pos.x && from.y == pos.y) ? 0 : 10;
	mouse_warp_      = true;

	WarpPointer(pos.x, pos.y);

	const auto scale = GetContentScaleFactor();
	context_->input().setMousePos({ static_cast<int>(pos.x * scale), static_cast<int>(pos.y * scale) });
}

// -----------------------------------------------------------------------------
// Locks/unlocks the mouse cursor.
// A locked cursor is invisible and is wrapped to the opposite edge of the
// canvas when it nears an edge (see mouseLook3d)
// -----------------------------------------------------------------------------
void MapCanvas::lockMouse(bool lock)
{
	if (lock)
	{
		// Save current mouse position
		auto mouse_pos      = ScreenToClient(wxGetMousePosition());
		mouse_locked_pos_.x = mouse_pos.x;
		mouse_locked_pos_.y = mouse_pos.y;
		mouse_look_last_    = { mouse_pos.x, mouse_pos.y };
		mouse_warp_wait_    = 0;

		// Hide cursor
		if (map3d_mlook_type == 1)
			ui::setCursor(this, ui::MouseCursor::Move);
		else
		{
			wxImage img(32, 32, true);
			img.SetMask(true);
			img.SetMaskColour(0, 0, 0);
			SetCursor(wxCursor(img));
		}
	}
	else
	{
		// Show cursor
		SetCursor(wxNullCursor);

		// Move mouse back to original position (if it was initially moved to lock)
		if (map3d_mlook_type != 1 && mouse_locked_pos_.x != -1 && mouse_locked_pos_.y != -1)
		{
			warpMouse(mouse_locked_pos_);
			mouse_locked_pos_ = { -1, -1 };
		}
	}
}

// -----------------------------------------------------------------------------
// Handles 3d mode mouselook
// -----------------------------------------------------------------------------
void MapCanvas::mouseLook3d()
{
	if (!HasFocus())
		return;

	// Check for 3d mode
	if (context_->editMode() != Mode::Visual)
		return;

	auto overlay_current = context_->currentOverlay();
	if (!overlay_current || !overlay_current->isActive() || overlay_current->allow3dMlook())
	{
		const auto  mouse_client_pos = ScreenToClient(wxGetMousePosition());
		const Vec2i pos{ mouse_client_pos.x, mouse_client_pos.y };

		// Hack to account for asynchronous mouse warps (GTK)
		if (mouse_warp_wait_ > 0)
		{
			// If the cursor is still near the old position, ignore it for now
			if (distSquared(pos, mouse_warp_from_) <= distSquared(pos, mouse_look_last_))
			{
				if (--mouse_warp_wait_ == 0)
					mouse_look_last_ = pos; // Waited too long, resync
				return;
			}
			mouse_warp_wait_ = 0;
		}

		// Get relative movement since the last reading, in physical pixels
		const double scale = GetContentScaleFactor();
		const double xrel  = (pos.x - mouse_look_last_.x) * scale;
		const double yrel  = (pos.y - mouse_look_last_.y) * scale;
		mouse_look_last_   = pos;
		if (xrel != 0 || yrel != 0)
			context_->camera3d().look(xrel, yrel);

		// Wrap the pointer to the opposite side when it nears the edge of the
		// canvas
		const auto  size = GetSize();
		const Vec2i target{ wrapCoord(pos.x, size.x), wrapCoord(pos.y, size.y) };
		if (target.x != pos.x || target.y != pos.y)
			warpMouse(target);
	}
}

// -----------------------------------------------------------------------------
// Called when the key bind [name] is pressed
// -----------------------------------------------------------------------------
void MapCanvas::onKeyBindPress(string_view name)
{
	// Screenshot
	// TODO: Implement this?
#if 0
	if (name == "map_screenshot")
	{
		// Capture shot
		// auto shot = capture();
		sf::Texture tex;
		tex.create(RenderWindow::getSize().x, RenderWindow::getSize().y);
		tex.update(*this);
		auto shot = tex.copyToImage();

		// Remove alpha
		// sf::Image kinda sucks, shouldn't have to do it like this
		for (unsigned x = 0; x < shot.getSize().x; x++)
		{
			for (unsigned y = 0; y < shot.getSize().y; y++)
			{
				auto col = shot.getPixel(x, y);
				shot.setPixel(x, y, sf::Color(col.r, col.g, col.b, 255));
			}
		}

		// Save to file
		wxDateTime date;
		date.SetToCurrent();
		auto timestamp = date.FormatISOCombined('-');
		timestamp.Replace(":", "");
		auto filename = app::path(fmt::format("sladeshot-{}.png", wxutil::strToView(timestamp)), app::Dir::User);
		if (shot.saveToFile(filename))
		{
			// Editor message if the file is actually written, with full path
			context_->addEditorMessage(fmt::format("Screenshot taken ({})", filename));
		}
		else
		{
			// Editor message also if the file couldn't be written
			context_->addEditorMessage(fmt::format("Screenshot failed ({})", filename));
		}
	}
#endif
}

// -----------------------------------------------------------------------------
// Update and redraw the canvas if necessary
// -----------------------------------------------------------------------------
void MapCanvas::update()
{
	if (!context_->map().isOpen())
		return;

	// Get time since last update
	auto frametime = sf_clock_->getElapsedTime().asSeconds() * 1000.0;

	// Don't update if we haven't reached the time for the next frame yet
	if (frametime < next_frame_ms_)
	{
		// If the timer already expired (one-shot fired early) but we're not
		// in the idle-spin window yet, restart it for the remaining time so
		// we don't stall until the next external event.
		if (!timer_.IsRunning())
		{
			auto remaining = std::max(1L, static_cast<long>(next_frame_ms_ - frametime) - 14);
			timer_.Start(remaining, wxTIMER_ONE_SHOT);
		}

		return;
	}

	sf_clock_->restart();
	timer_.Stop();

	// Handle 3d mode mouselook
	if (context_->input().mouseState() == Input::MouseState::MouseLook && map3d_mlook_type != 1)
		mouseLook3d();

	// Update editor context (animations, camera, etc.)
	context_->update(frametime);

	// Calculate next frame time
	next_frame_ms_ = context_->throttleFramerate() ? fpsToMs(map_maxfps_bg) : fpsToMs(map_maxfps_fg);

	Refresh(false);

	// Schedule the timer to fire ~15ms before the next frame is due so that
	// onIdle's RequestMore() spin covers only the final ~15ms, giving accurate
	// frame timing without spinning the full interval and wasting CPU.
	auto timer_ms = std::max(1L, next_frame_ms_ - 14);
	timer_.Start(timer_ms, wxTIMER_ONE_SHOT);
}


// -----------------------------------------------------------------------------
//
// MapCanvas Class Events
//
// -----------------------------------------------------------------------------

// ReSharper disable CppMemberFunctionMayBeConst
// ReSharper disable CppParameterMayBeConstPtrOrRef

// -----------------------------------------------------------------------------
// Called when the canvas is resized
// -----------------------------------------------------------------------------
void MapCanvas::onSize(wxSizeEvent& e)
{
	// Update screen limits
	const wxSize size = GetSize() * GetContentScaleFactor();
	context_->renderer().setViewSize(size.x, size.y);

	e.Skip();
}

// -----------------------------------------------------------------------------
// Called when a key is pressed within the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onKeyDown(wxKeyEvent& e)
{
	// Send to editor
	context_->input().updateKeyModifiersWx(e.GetModifiers());
	context_->input().keyDown(KeyBind::keyName(e.GetKeyCode()));

	// Testing
	if (global::debug)
	{
		// if (e.GetKeyCode() == WXK_F6)
		//{
		//	Polygon2D poly;
		//	sf::Clock clock;
		//	log::info(1, "Generating polygons...");
		//	for (unsigned a = 0; a < context_->map().nSectors(); a++)
		//	{
		//		if (!poly.openSector(context_->map().sector(a)))
		//			log::info(1, "Splitting failed for sector {}", a);
		//	}
		//	// int ms = clock.GetElapsedTime() * 1000;
		//	// log::info(1, "Polygon generation took %dms", ms);
		// }
		if (e.GetKeyCode() == WXK_F7)
		{
			// Get nearest line
			auto line = context_->map().lines().nearest(context_->input().mousePosMap(), 999999);
			if (line)
			{
				SectorBuilder sbuilder;

				// Determine line side
				double side = geometry::lineSide(context_->input().mousePosMap(), line->seg());
				if (side >= 0)
					sbuilder.traceSector(&(context_->map()), line, true);
				else
					sbuilder.traceSector(&(context_->map()), line, false);
			}
		}
		if (e.GetKeyCode() == WXK_F5)
		{
			// Get nearest line
			auto line = context_->map().lines().nearest(context_->input().mousePosMap(), 999999);
			if (!line)
				return;

			// Get sectors
			auto sec1 = context_->map().lineSideSector(line, true);
			auto sec2 = context_->map().lineSideSector(line, false);
			int  i1   = -1;
			int  i2   = -1;
			if (sec1)
				i1 = sec1->index();
			if (sec2)
				i2 = sec2->index();

			context_->addEditorMessage(fmt::format("Front {} Back {}", i1, i2));
		}
		/*if (e.GetKeyCode() == WXK_F5 && context_->editMode() == Mode::Sectors)
		{
			PolygonSplitter splitter;
			splitter.setVerbose(true);
			splitter.openSector(context_->selection().hilightedSector());
			Polygon2D temp;
			splitter.doSplitting(&temp);
		}*/
	}

	// Update cursor in object edit mode
	// if (mouse_state == Input::MouseState::ObjectEdit)
	//	determineObjectEditState();

#ifndef __WXMAC__
	// Skipping events on OS X doesn't do anything but causes
	// sound alert (a.k.a. error beep) on every key press
	if (e.GetKeyCode() != WXK_UP
		&& e.GetKeyCode() != WXK_DOWN
		&& e.GetKeyCode() != WXK_LEFT
		&& e.GetKeyCode() != WXK_RIGHT
		&& e.GetKeyCode() != WXK_NUMPAD_UP
		&& e.GetKeyCode() != WXK_NUMPAD_DOWN
		&& e.GetKeyCode() != WXK_NUMPAD_LEFT
		&& e.GetKeyCode() != WXK_NUMPAD_RIGHT)
		e.Skip();
#endif // !__WXMAC__
}

// -----------------------------------------------------------------------------
// Called when a key is released within the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onKeyUp(wxKeyEvent& e)
{
	// Send to editor
	context_->input().updateKeyModifiersWx(e.GetModifiers());
	context_->input().keyUp(KeyBind::keyName(e.GetKeyCode()));

	e.Skip();
}

// -----------------------------------------------------------------------------
// Called when a mouse button is pressed within the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onMouseDown(wxMouseEvent& e)
{
	using namespace mapeditor;

	if (!HasFocus() && map_focus_click)
	{
		e.Skip();
		return;
	}

	// Send to editor context
	bool skip = true;
	auto x    = e.GetX() * GetContentScaleFactor();
	auto y    = e.GetY() * GetContentScaleFactor();
	context_->input().updateKeyModifiersWx(e.GetModifiers());
	if (e.LeftDown())
		skip = context_->input().mouseDown(Input::MouseButton::Left, x, y);
	else if (e.LeftDClick())
		skip = context_->input().mouseDown(Input::MouseButton::Left, x, y, true);
	else if (e.RightDown())
		skip = context_->input().mouseDown(Input::MouseButton::Right, x, y);
	else if (e.RightDClick())
		skip = context_->input().mouseDown(Input::MouseButton::Right, x, y, true);
	else if (e.MiddleDown())
		skip = context_->input().mouseDown(Input::MouseButton::Middle, x, y);
	else if (e.MiddleDClick())
		skip = context_->input().mouseDown(Input::MouseButton::Middle, x, y, true);
	else if (e.Aux1Down())
		skip = context_->input().mouseDown(Input::MouseButton::Mouse4, x, y);
	else if (e.Aux1DClick())
		skip = context_->input().mouseDown(Input::MouseButton::Mouse4, x, y, true);
	else if (e.Aux2Down())
		skip = context_->input().mouseDown(Input::MouseButton::Mouse5, x, y);
	else if (e.Aux2DClick())
		skip = context_->input().mouseDown(Input::MouseButton::Mouse5, x, y, true);

	if (skip)
	{
		// Set focus
		SetFocus();
		SetFocusFromKbd();

		e.Skip();
	}
}

// -----------------------------------------------------------------------------
// Called when a mouse button is released within the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onMouseUp(wxMouseEvent& e)
{
	using namespace mapeditor;

	// Send to editor context
	bool skip = true;
	context_->input().updateKeyModifiersWx(e.GetModifiers());
	if (e.LeftUp())
		skip = context_->input().mouseUp(Input::MouseButton::Left);
	else if (e.RightUp())
		skip = context_->input().mouseUp(Input::MouseButton::Right);
	else if (e.MiddleUp())
		skip = context_->input().mouseUp(Input::MouseButton::Middle);
	else if (e.Aux1Up())
		skip = context_->input().mouseUp(Input::MouseButton::Mouse4);
	else if (e.Aux2Up())
		skip = context_->input().mouseUp(Input::MouseButton::Mouse5);

	if (skip)
		e.Skip();
}

// -----------------------------------------------------------------------------
// Called when the mouse cursor is moved within the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onMouseMotion(wxMouseEvent& e)
{
	if (!HasFocus())
	{
		e.Skip();
		return;
	}

	// Update as fast as possible while mouse is moving
	next_frame_ms_ = fpsToMs(map_maxfps_fg);

	// Ignore if it was generated by a mouse pointer warp
	if (mouse_warp_)
	{
		mouse_warp_ = false;
		e.Skip();
		return;
	}

	// Update mouse variables
	if (!context_->input().mouseMove(e.GetX() * GetContentScaleFactor(), e.GetY() * GetContentScaleFactor()))
		return;

	e.Skip();
}

// -----------------------------------------------------------------------------
// Called when the mouse wheel is moved
// -----------------------------------------------------------------------------
void MapCanvas::onMouseWheel(wxMouseEvent& e)
{
	// wxGTK has a bug causing duplicate wheel events, but the duplicates have
	// exactly the same timestamp, which makes them easy to detect
	if (e.GetTimestamp() == last_wheel_timestamp_)
		return;
	else
		last_wheel_timestamp_ = e.GetTimestamp();

	context_->input().setMousePos(
		{ static_cast<int>(e.GetX() * GetContentScaleFactor()), static_cast<int>(e.GetY() * GetContentScaleFactor()) });
	context_->input().mouseWheel(static_cast<double>(e.GetWheelRotation()) / static_cast<double>(e.GetWheelDelta()));
}

// -----------------------------------------------------------------------------
// Called when the mouse cursor leaves the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onMouseLeave(wxMouseEvent& e)
{
	context_->input().mouseLeave();

	e.Skip();
}

// -----------------------------------------------------------------------------
// Called when the mouse cursor enters the canvas
// -----------------------------------------------------------------------------
void MapCanvas::onMouseEnter(wxMouseEvent& e)
{
	// Set focus
	// SetFocus();

	e.Skip();
}

// -----------------------------------------------------------------------------
// Called when the canvas is idle
// -----------------------------------------------------------------------------
void MapCanvas::onIdle(wxIdleEvent& e)
{
	if (app::handlingException())
		return;

	update();

	// If a frame is imminent (within ~15ms), keep requesting idle events so
	// the clock-based gate in update() fires at the precise moment rather than
	// waiting for the next timer tick (~15ms coarse resolution on Windows) to
	// avoid stutter.
	if (context_->map().isOpen())
	{
		auto elapsed = sf_clock_->getElapsedTime().asSeconds() * 1000.0;
		if (elapsed >= next_frame_ms_ - 15)
			e.RequestMore();
	}
}

// -----------------------------------------------------------------------------
// Called when the canvas timer is triggered
// -----------------------------------------------------------------------------
void MapCanvas::onRefreshTimer(wxTimerEvent& e)
{
	update();
}

// -----------------------------------------------------------------------------
// Called when the canvas loses or gains focus
// -----------------------------------------------------------------------------
void MapCanvas::onFocus(wxFocusEvent& e)
{
	if (e.GetEventType() == wxEVT_KILL_FOCUS)
	{
		// Unlock the mouse on losing focus
		context_->lockMouse(false);
		mouse_looking_ = false;

		context_->input().mouseLeave();
	}

	if (e.GetEventType() == wxEVT_SET_FOCUS)
	{
		// Restore mouse lock if we were mouselooking before losing focus
		if (context_->input().mouseState() == Input::MouseState::MouseLook)
		{
			context_->lockMouse(true);
			mouse_looking_ = true;
		}
	}

	Refresh(false);
}
