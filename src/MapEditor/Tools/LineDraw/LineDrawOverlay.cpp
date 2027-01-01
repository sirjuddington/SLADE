
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    LineDrawOverlay.cpp
// Description: Overlay for the line and shape drawing tools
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
#include "LineDrawOverlay.h"
#include "General/ColourConfiguration.h"
#include "Geometry/Geometry.h"
#include "LineDrawController.h"
#include "MapEditor/Edit/LineDraw.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/Renderer/Renderer.h"
#include "OpenGL/Draw2D.h"
#include "OpenGL/View.h"
#include "SLADEMap/MapObject/MapVertex.h"
#include "SLADEMap/MapObjectList/VertexList.h"
#include "SLADEMap/SLADEMap.h"
#include "Utility/MathStuff.h"

using namespace slade;
using namespace gl::draw2d;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// External Variables
//
// -----------------------------------------------------------------------------
EXTERN_CVAR(Bool, map2d_vertex_round)
EXTERN_CVAR(Int, map2d_vertex_size)


// -----------------------------------------------------------------------------
//
// LineDrawOverlay Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// LineDrawOverlay Constructor
// -----------------------------------------------------------------------------
LineDrawOverlay::LineDrawOverlay(MapEditContext& context, LineDraw& line_draw) :
	context_(&context),
	line_draw_(&line_draw)
{
}

// -----------------------------------------------------------------------------
// Draw the overlay for the line/shape drawing tool
// -----------------------------------------------------------------------------
void LineDrawOverlay::drawOverlay(Context& dc) const
{
	// Determine end point
	auto end = context_->renderer().view().canvasPos(context_->input().mousePos());
	if (context_->input().shiftDown())
	{
		// If shift is held down, snap to the nearest vertex (if any)
		if (auto vertex = context_->map().vertices().nearest(end))
		{
			end.x = vertex->xPos();
			end.y = vertex->yPos();
		}
	}
	else if (context_->gridSnap())
	{
		// Otherwise, snap to grid if needed
		end.x = context_->snapToGrid(end.x);
		end.y = context_->snapToGrid(end.y);
	}

	// Draw lines
	int npoints = line_draw_->nPoints();
	dc.setColourFromConfig(ccfg::MapEditor::LineDraw);
	dc.line_thickness = 2.0f;
	vector<Rectf> lines;
	if (npoints > 1)
	{
		for (int a = 0; a < npoints - 1; a++)
		{
			lines.emplace_back(line_draw_->point(a), line_draw_->point(a + 1));
			lines.push_back(geometry::lineTab(lines.back()));
		}
	}
	if (npoints > 0 && line_draw_->state() == LineDraw::State::Line)
	{
		lines.emplace_back(line_draw_->point(npoints - 1), end);
		lines.push_back(geometry::lineTab(lines.back()));
	}
	dc.drawLines(lines);

	// Draw line lengths
	dc.view = &context_->renderer().screenView();
	dc.font = Font::Bold;
	if (npoints > 1)
	{
		for (int a = 0; a < npoints - 1; a++)
			drawLineLength(dc, line_draw_->point(a), line_draw_->point(a + 1));
	}
	if (npoints > 0 && line_draw_->state() == LineDraw::State::Line)
		drawLineLength(dc, line_draw_->point(npoints - 1), end);
	dc.view = &context_->renderer().view();

	// Draw points
	auto          ps_type = map2d_vertex_round ? PointSpriteType::Circle : PointSpriteType::Textured;
	vector<Vec2f> points;
	for (auto& point : line_draw_->points())
		points.emplace_back(point);
	if (line_draw_->state() == LineDraw::State::Line || line_draw_->state() == LineDraw::State::ShapeOrigin)
		points.emplace_back(end);
	dc.pointsprite_type   = ps_type;
	dc.pointsprite_radius = map2d_vertex_size / dc.view->scale(true).x;
	dc.drawPointSprites(points);
}

// -----------------------------------------------------------------------------
// Draws text showing the length from [p1] to [p2]
// -----------------------------------------------------------------------------
void LineDrawOverlay::drawLineLength(Context& dc, const Vec2d& p1, const Vec2d& p2) const
{
	auto& view = context_->renderer().view();

	// Determine distance in screen scale
	double tdist = 20 / view.scale(true).x;

	// Determine line midpoint and front vector
	Vec2d mid(p1.x + (p2.x - p1.x) * 0.5, p1.y + (p2.y - p1.y) * 0.5);
	Vec2d vec(-(p2.y - p1.y), p2.x - p1.x);
	vec = glm::normalize(vec);

	// Determine point to place the text
	Vec2d tp(mid.x + (vec.x * tdist), mid.y + (vec.y * tdist));

	// Determine text half-height for vertical alignment
	auto   length = fmt::format("{}", math::round(glm::distance(p1, p2)));
	double hh     = textExtents(length, dc.font).y * 0.5;

	// Draw text
	dc.text_alignment = Align::Center;
	dc.drawText(length, Vec2f(view.screenX(tp.x), view.screenY(tp.y) - hh));
}
