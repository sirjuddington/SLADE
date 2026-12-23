// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    CurveTool.cpp
// Description: Map Editor curve tool implementation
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
#include "CurveTool.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/SectorBuilder.h"
#include "Utility/MathStuff.h"
#include "SLADEMap/SLADEMap.h"
#include "SLADEMap/MapObject/MapLine.h"
#include "SLADEMap/MapObject/MapSector.h"
#include "SLADEMap/MapObject/MapSide.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
DCVAR(Bool, curve_circular, false, CVar::Flag::Save, "Create circular curves")
DCVAR(Bool, curve_flip, false, CVar::Flag::Save, "Flip curvature direction to back side")
DCVAR(Int, curve_split_count, 5, CVar::Flag::Save, "Number of splits per line for curves")
DCVAR(Float, curve_distance, 16, CVar::Flag::Save, "Maximum distance of curve from the line")
DCVAR(Float, curve_angle, 90, CVar::Flag::Save, "Angle between curve ends in degrees")


// -----------------------------------------------------------------------------
//
// CurveTool Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Begin applying a curve to a line
// -----------------------------------------------------------------------------
void CurveTool::begin(const std::vector<MapLine*>& lines)
{
	for (MapLine *line: lines)
		curves_.emplace_back(line);

	// Pre-calculate the current curves
	update();
}

// -----------------------------------------------------------------------------
// Applies the curves and resets the operation
// -----------------------------------------------------------------------------
void CurveTool::apply()
{
	// Go through all curves
	for (Curve& curve: curves_)
	{
		applyCurve(curve);
	}

	curves_.clear();
}

// -----------------------------------------------------------------------------
// Cancel the line splitting operation
// -----------------------------------------------------------------------------
void CurveTool::cancel()
{
	curves_.clear();
}


// -----------------------------------------------------------------------------
// Applies a single curve
// -----------------------------------------------------------------------------
void CurveTool::applyCurve(Curve& curve)
{
	// Determine, which lines have been added
	unsigned nl_start = context_->map().nLines();
	// First add the curve
	auto &curve_points = curve.curve_points;
	std::vector<Vec2d> points;
	points.push_back(curve.curveStart());
	points.insert(points.end(), curve_points.begin(), curve_points.end());
	points.push_back(curve.curveEnd());
	context_->map().createPolyline(points);

	// Collect all lines added this way for later correction
	std::vector<MapLine*> new_lines;
	for (unsigned idx=nl_start; idx < context_->map().nLines(); idx++)
		new_lines.push_back(context_->map().line(idx));

	// Then update the sectors and remove the lines
	MapSector *back_sector = curve.backSector();

	// Trace the outline of the front sector
	SectorBuilder sector_builder;
	sector_builder.traceSector(&context_->map(), curve.line, !curve_flip);

	if (!back_sector)
	{
		// There is no back sector, so removing the line will make the front face disappear
		// This is independent of whether the front face was just created (due to closing
		// the line with the curve), or whether there already was a face on that side

		// Go through all inner sides of the front face and remove them
		std::vector<unsigned> sides_to_remove;
		for (const SectorBuilder::Edge& edge: sector_builder.edges())
		{
			const MapSide *side = (edge.front ? edge.line->s1() : edge.line->s2());

			if (side)
				sides_to_remove.push_back(side->index());
		}

		context_->map().removeSides(sides_to_remove);
	}
	else
	{
		// The back sector spills over into the front sector
		// We copy the back sector to all parts of the front sector

		sector_builder.createSector(back_sector);
	}

	// Finally remove the original line
	context_->map().removeLine(curve.line);

	// Flip newly created lines if they do not have a front sector left
	for (MapLine *line: new_lines)
		if (!line->s1() && line->s2())
			line->flip();
}

// -----------------------------------------------------------------------------
// Calculate the curve points
// -----------------------------------------------------------------------------
void CurveTool::update()
{
	for (Curve& curve: curves_)
	{
		curve.calculatePoints();
	}
}

// -----------------------------------------------------------------------------
// Flip curve direction
// -----------------------------------------------------------------------------
void CurveTool::flipDirection()
{
	curve_flip = !curve_flip;

	update();
}

// -----------------------------------------------------------------------------
// Change number of splits
// -----------------------------------------------------------------------------
void CurveTool::changeSplits(int amount)
{
	curve_split_count = wxMax(1, curve_split_count + amount);

	update();
}

// -----------------------------------------------------------------------------
// Change curve distance of splits
// -----------------------------------------------------------------------------
void CurveTool::changeCurveDistance(double amount)
{
	// Update only if in ellipse mode, otherwise change is invisible
	// any may be surprising when switching back
	if (!curve_circular)
	{
		curve_distance = curve_distance + amount;

		update();
	}
}


// -----------------------------------------------------------------------------
//
// CurveTool::Curve Struct Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// Get the front side (towards the curve) of the line [or null]
// -----------------------------------------------------------------------------
MapSide *CurveTool::Curve::frontSide() const
{
	return (curve_flip ? line->s2() : line->s1());
}

// -----------------------------------------------------------------------------
// Get the front side (away from the curve) of the line [or null]
// -----------------------------------------------------------------------------
MapSide *CurveTool::Curve::backSide() const
{
	return (curve_flip ? line->s1() : line->s2());
}

// -----------------------------------------------------------------------------
// Get the front sector (towards the curve) of the line [or null]
// -----------------------------------------------------------------------------
MapSector* CurveTool::Curve::frontSector() const
{
	const MapSide* side = frontSide();
	if (!side)
		return nullptr;
	
	return side->sector();
}

// -----------------------------------------------------------------------------
// Get the back sector (away from the curve) of the line [or null]
// -----------------------------------------------------------------------------
MapSector* CurveTool::Curve::backSector() const
{
	const MapSide* side = backSide();
	if (!side)
		return nullptr;
	
	return side->sector();
}

// -----------------------------------------------------------------------------
// Get the start point of the curve (considers flipping)
// -----------------------------------------------------------------------------
Vec2d CurveTool::Curve::curveStart() const
{
	return (curve_flip ? line->start() : line->end());
}

// -----------------------------------------------------------------------------
// Get the end point of the curve (considers flipping)
// -----------------------------------------------------------------------------
Vec2d CurveTool::Curve::curveEnd() const
{
	return (curve_flip ? line->end() : line->start());
}


// -----------------------------------------------------------------------------
// Calculate curve points for this curve
// -----------------------------------------------------------------------------
void CurveTool::Curve::calculatePoints()
{
	// Note that curveStart is the end of the line and vice versa
	// We want to generate the points so that they are in CW direction,
	// enclosing a new sector together with the edge selected according
	// to the flip setting.
	const Vec2d start = curveStart();
	const Vec2d end = curveEnd();

	// Vector in the reverse direction of the edge
	const Vec2d xvec = end - start;
	// Ensure that yvec points right from the base edge
	// (i.e., left from the curve direction)
	const auto yvec = Vec2d(-xvec.y, xvec.x);
	const double xlength = glm::length(xvec);

	const double half_angle = curve_angle * slade::math::PI / 180.0 / 2.0;
	// Semi-axes in x- and y-direction
	const double semi_x = xlength / (2*sin(half_angle));
	const double semi_y = (
		curve_circular
		? semi_x
		: curve_distance / (1-cos(half_angle))
	);

	// X-Axis vector
	const Vec2d xvec_ellipse = xvec * semi_x / xlength;
	const Vec2d yvec_ellipse = yvec * semi_y / xlength;

	// Center of the ellipse
	const Vec2d center = (start + end) / 2.0 - yvec_ellipse * cos(half_angle);

	// Generate the points between the endpoints
	const double angle_step = 2*half_angle/(1+curve_split_count);
	double angle = -half_angle + angle_step;
	
	curve_points.clear();
	for (unsigned i = 0; i < curve_split_count; i++)
	{
		curve_points.push_back(center + xvec_ellipse * sin(angle) + yvec_ellipse * cos(angle));
		angle += angle_step;
	}
}
