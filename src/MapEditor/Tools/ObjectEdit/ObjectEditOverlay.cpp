
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    ObjectEditOverlay.cpp
// Description: Overlay for the object edit tool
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
#include "ObjectEditOverlay.h"
#include "General/ColourConfiguration.h"
#include "Geometry/Geometry.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/Renderer/2D/MapRenderer2D.h"
#include "MapEditor/Renderer/Renderer.h"
#include "ObjectEdit.h"
#include "ObjectEditController.h"
#include "OpenGL/Draw2D.h"
#include "OpenGL/LineBuffer.h"
#include "OpenGL/View.h"

using namespace slade;
using namespace gl::draw2d;


// -----------------------------------------------------------------------------
//
// ObjectEditOverlay Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// ObjectEditOverlay Constructor
// -----------------------------------------------------------------------------
ObjectEditOverlay::ObjectEditOverlay(mapeditor::ObjectEditController& controller) :
	controller_(&controller),
	lb_box_(std::make_unique<LineBuffer>())
{
}

// -----------------------------------------------------------------------------
// Draw the overlay for the object edit tool
// -----------------------------------------------------------------------------
void ObjectEditOverlay::drawOverlay(Context& dc) const
{
	using State = mapeditor::ObjectEdit::State;

	auto& group       = controller_->objectEdit().group();
	auto  edit_state  = controller_->objectEdit().state();
	auto  context     = controller_->context();
	auto& renderer    = context->renderer();
	auto& renderer_2d = context->renderer().renderer2D();

	// Map objects
	// TODO: See if it's feasible to move this here
	renderer_2d.renderObjectEditGroup(dc, &group);

	// Bounding box
	auto  bbox = group.bbox();
	auto& view = renderer.view();
	bbox.min.x -= 4 / view.scale(true).x;
	bbox.min.y -= 4 / view.scale(true).x;
	bbox.max.x += 4 / view.scale(true).x;
	bbox.max.y += 4 / view.scale(true).x;

	// Setup draw options
	dc.colour         = colourconfig::colour(ccfg::MapEditor::ObjectEdit);
	dc.colour.a       = 255;
	dc.blend          = Blend::Normal;
	dc.line_thickness = 2.0f;
	setBlend(dc.blend);

	if (controller_->objectEdit().rotating())
	{
		// Rotate

		// Bbox
		Vec2d mid(bbox.min.x + bbox.width() * 0.5, bbox.min.y + bbox.height() * 0.5);
		auto  bl = geometry::rotatePoint(mid, bbox.min, group.rotation());
		auto  tl = geometry::rotatePoint(mid, Vec2d(bbox.min.x, bbox.max.y), group.rotation());
		auto  tr = geometry::rotatePoint(mid, bbox.max, group.rotation());
		auto  br = geometry::rotatePoint(mid, Vec2d(bbox.max.x, bbox.min.y), group.rotation());
		dc.drawLines({ { tl, bl }, { bl, br }, { br, tr }, { tr, tl } });

		// Top Left
		float rad         = 4.0f / view.scale(true).x;
		dc.line_thickness = 1.0f;
		if (edit_state == State::TopLeft)
			dc.drawRect({ tl.x - rad, tl.y - rad, tl.x + rad, tl.y + rad });
		else
			dc.drawRectOutline({ tl.x - rad, tl.y - rad, tl.x + rad, tl.y + rad });

		// Bottom Left
		if (edit_state == State::BottomLeft)
			dc.drawRect({ bl.x - rad, bl.y - rad, bl.x + rad, bl.y + rad });
		else
			dc.drawRectOutline({ bl.x - rad, bl.y - rad, bl.x + rad, bl.y + rad });

		// Top Right
		if (edit_state == State::TopRight)
			dc.drawRect({ tr.x - rad, tr.y - rad, tr.x + rad, tr.y + rad });
		else
			dc.drawRectOutline({ tr.x - rad, tr.y - rad, tr.x + rad, tr.y + rad });

		// Bottom Right
		if (edit_state == State::BottomRight)
			dc.drawRect({ br.x - rad, br.y - rad, br.x + rad, br.y + rad });
		else
			dc.drawRectOutline({ br.x - rad, br.y - rad, br.x + rad, br.y + rad });
	}
	else
	{
		// Move/scale
		float width;

		// Left
		if (edit_state == State::Move
			|| edit_state == State::Left
			|| edit_state == State::TopLeft
			|| edit_state == State::BottomLeft)
			width = 4.0f;
		else
			width = 2.0f;
		lb_box_->add2d(bbox.min.x, bbox.min.y, bbox.min.x, bbox.max.y, glm::vec4{ 1.0f }, width);

		// Bottom
		if (edit_state == State::Move
			|| edit_state == State::Bottom
			|| edit_state == State::BottomLeft
			|| edit_state == State::BottomRight)
			width = 4.0f;
		else
			width = 2.0f;
		lb_box_->add2d(bbox.min.x, bbox.min.y, bbox.max.x, bbox.min.y, glm::vec4{ 1.0f }, width);

		// Right
		if (edit_state == State::Move
			|| edit_state == State::Right
			|| edit_state == State::TopRight
			|| edit_state == State::BottomRight)
			width = 4.0f;
		else
			width = 2.0f;
		lb_box_->add2d(bbox.max.x, bbox.max.y, bbox.max.x, bbox.min.y, glm::vec4{ 1.0f }, width);

		// Top
		if (edit_state == State::Move
			|| edit_state == State::Top
			|| edit_state == State::TopLeft
			|| edit_state == State::TopRight)
			width = 4.0f;
		else
			width = 2.0f;
		lb_box_->add2d(bbox.max.x, bbox.max.y, bbox.min.x, bbox.max.y, glm::vec4{ 1.0f }, width);

		lb_box_->push();
		lb_box_->draw(dc.view, dc.colour);
	}

	// Line length
	Vec2d nl_v1, nl_v2;
	if (group.nearestLineEndpoints(view.canvasPos(context->input().mousePos()), 128 / view.scale().x, nl_v1, nl_v2))
	{
		Vec2d mid(nl_v1.x + ((nl_v2.x - nl_v1.x) * 0.5), nl_v1.y + ((nl_v2.y - nl_v1.y) * 0.5));
		int   length = glm::distance(nl_v1, nl_v2);
		auto  pos    = view.screenPos(mid.x, mid.y);
		pos.y -= 8.0f;

		dc.view           = &renderer.screenView();
		dc.text_style     = TextStyle::Outline;
		dc.colour         = ColRGBA::WHITE;
		dc.outline_colour = ColRGBA::BLACK;
		dc.font           = Font::Bold;
		dc.text_alignment = Align::Center;
		dc.drawText(fmt::format("{}", length), pos);
	}
}
