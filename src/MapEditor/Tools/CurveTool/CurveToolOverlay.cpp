
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    CurveToolOverlay.cpp
// Description: CurveToolOverlay class - Handle drawing in curve tool mode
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
#include "CurveToolOverlay.h"
#include "CurveTool.h"
#include "CurveToolController.h"
#include "General/CVar.h"
#include "General/ColourConfiguration.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/Renderer/Renderer.h"
#include "OpenGL/Draw2D.h"
#include "OpenGL/OpenGL.h"
#include "OpenGL/View.h"

using namespace slade;
using namespace mapeditor;
using namespace gl;
using namespace draw2d;


// -----------------------------------------------------------------------------
//
// External Variables
//
// -----------------------------------------------------------------------------
EXTERN_CVAR(Bool, map2d_vertex_round)
EXTERN_CVAR(Int, map2d_vertex_size)


// -----------------------------------------------------------------------------
//
// CurveToolOverlay Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// CurveToolOverlay Constructor
// -----------------------------------------------------------------------------
CurveToolOverlay::CurveToolOverlay(CurveToolController& controller) : controller_(&controller) {}

// -----------------------------------------------------------------------------
// CurveToolOverlay destructor
// -----------------------------------------------------------------------------
CurveToolOverlay::~CurveToolOverlay() = default;

// -----------------------------------------------------------------------------
// Draw the curve points
// -----------------------------------------------------------------------------
void CurveToolOverlay::drawOverlay(Context& dc) const
{
	auto& curves = controller_->curveTool()->curves();

	dc.setColourFromConfig(ccfg::MapEditor::LineDraw);

	// Draw the lines
	dc.line_thickness = 2.0f;
	vector<Rectf> lines_to_draw;
	for (auto& curve : curves)
	{
		Vec2d last = curve.curveStart();

		for (Vec2d point : curve.curve_points)
		{
			lines_to_draw.emplace_back(last, point);
			last = point;
		}
		lines_to_draw.emplace_back(last, curve.curveEnd());
	}
	dc.drawLines(lines_to_draw);

	// Draw the points on top
	for (auto& curve : curves)
	{
		// Draw points
		auto ps_type          = map2d_vertex_round ? PointSpriteType::Circle : PointSpriteType::Textured;
		dc.pointsprite_type   = ps_type;
		dc.pointsprite_radius = map2d_vertex_size / controller_->context()->renderer().view().scale(true).x;
		dc.drawPointSprites(curve.curve_points);
	}
}
