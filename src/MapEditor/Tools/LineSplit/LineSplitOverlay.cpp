
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    LineSplitOverlay.cpp
// Description: LineSplitOverlay class - Tool overlay for line split tool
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
#include "LineSplitOverlay.h"
#include "General/CVar.h"
#include "General/ColourConfiguration.h"
#include "LineSplit.h"
#include "LineSplitController.h"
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
// LineSplitOverlay Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// LineSplitOverlay Constructor
// -----------------------------------------------------------------------------
LineSplitOverlay::LineSplitOverlay(LineSplitController& controller) : controller_(&controller) {}

// -----------------------------------------------------------------------------
// Draw the line split points
// -----------------------------------------------------------------------------
void LineSplitOverlay::drawOverlay(Context& dc) const
{
	auto& intermediate_points = controller_->lineSplit()->intermediatePoints();

	for (auto& points : intermediate_points)
	{
		dc.setColourFromConfig(colourconfig::MapEditor::LineDraw);

		// Draw points
		auto ps_type          = map2d_vertex_round ? PointSpriteType::Circle : PointSpriteType::Textured;
		dc.pointsprite_type   = ps_type;
		dc.pointsprite_radius = map2d_vertex_size / controller_->context()->renderer().view().scale(true).x;
		dc.drawPointSprites(points);
	}
}
