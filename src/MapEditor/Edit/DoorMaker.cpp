// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    DoorMaker.cpp
// Description: Map Editor door maker implementation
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
#include "DoorMaker.h"
#include "Game/Configuration.h"
#include "MapEditor/MapEditContext.h"
#include "SLADEMap/MapObject/MapLine.h"
#include "SLADEMap/MapObject/MapSector.h"
#include "SLADEMap/MapObject/MapSide.h"
#include "SLADEMap/MapObjectList/SectorList.h"
#include "SLADEMap/SLADEMap.h"

using namespace slade;
using namespace mapeditor;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
DCVAR(String, door_texture_door, "-", CVar::Save, "Door Maker: Door texture")
DCVAR(String, door_texture_frame, "-", CVar::Save, "Door Maker: Frame texture")
DCVAR(String, door_flat_ceiling, "-", CVar::Save, "Door Maker: Ceiling flat")
DCVAR(String, door_flat_floor, "-", CVar::Save, "Door Maker: Floor flat")
DCVAR(Bool, door_reset_texture_offsets, true, CVar::Save, "Door Maker: Reset Texture Offsets")
DCVAR(Bool, door_apply_actions, true, CVar::Save, "Door Maker: Apply Actions")
DCVAR(Bool, door_apply_tag, true, CVar::Save, "Door Maker: Apply Tag")


// -----------------------------------------------------------------------------
//
// DoorMaker Class Functions
//
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// DoorMaker constructor
// -----------------------------------------------------------------------------
DoorMaker::DoorMaker(MapEditContext& context, const std::vector<MapSector*>& sectors) :
	context_(&context),
	sectors_(sectors)
{
}

// -----------------------------------------------------------------------------
// Check for existing specials on the lines
// -----------------------------------------------------------------------------
bool DoorMaker::haveSpecials() const
{
	// TODO
	return false;
}

// -----------------------------------------------------------------------------
// Check for needle lines
// -----------------------------------------------------------------------------
bool DoorMaker::haveNeedleLines() const
{
	for (auto sector : sectors_)
	{
		for (auto side : sector->connectedSides())
		{
			auto line = side->parentLine();
			if (line->doubleSector())
				return true;
		}
	}
	return false;
}

// -----------------------------------------------------------------------------
// Make the doors
// -----------------------------------------------------------------------------
void DoorMaker::makeDoors(SLADEMap& map)
{
	for (auto sector : sectors_)
	{
		makeDoor(map, sector);
	}
	// TODO
}

// -----------------------------------------------------------------------------
// Make a door for a single sector
// -----------------------------------------------------------------------------
void DoorMaker::makeDoor(SLADEMap& map, MapSector* sector)
{
	// Set the floor and ceiling textures
	sector->setFloorTexture(door_flat_floor);
	sector->setCeilingTexture(door_flat_ceiling);

	// Set the ceiling height to the floor height
	sector->setCeilingHeight(sector->planeHeight<map::SectorSurfaceType::Floor>());

	int sector_tag = 0;
	if (door_apply_tag)
	{
		// Apply a tag
		sector_tag = map.sectors().firstFreeId();
		sector->setTag(sector_tag);
	}

	// Apply the track and door textures
	for (auto side : sector->connectedSides())
	{
		auto line = side->parentLine();
		if (line->s1() && line->s2())
		{
			// Double-sided line
			if (!line->doubleSector())
			{
				// Not a needle-line -> door line

				// Apply the texture
				side->setTexMiddle(door_texture_door);

				// Ensure that door sector is on the back side
				if (side->sector() == sector)
				{
					side->parentLine()->flip();
				}

				if (door_reset_texture_offsets)
				{
					// Reset texture offsets
					resetTextureOffsets(map, side);
				}

				if (door_apply_actions)
				{
					// Set actions
					// TODO
				}
			}
		}
		else
		{
			// Single-sided line

			// Apply frame texture
			side->setTexMiddle(door_texture_frame);

			// Make this lower unpegged
			game::configuration().setLineBasicFlag("dontpegbottom", side->parentLine(), map.currentFormat(), true);

			if (door_reset_texture_offsets)
			{
				// Reset texture offsets
				resetTextureOffsets(map, side);
			}
		}
	}
}

// -----------------------------------------------------------------------------
// Reset texture offsets on the given texture
// -----------------------------------------------------------------------------
void DoorMaker::resetTextureOffsets(SLADEMap& map, MapSide* side)
{
	bool is_udmf = map.currentFormat() == MapFormat::UDMF;

	if (is_udmf && game::configuration().featureSupported(game::UDMFFeature::TextureOffsets))
	{
		// Reset only the mid-offsets.
		// We compensate the overall offsets
		side->setFloatProperty("offsetx_mid", -side->texOffsetX());
		side->setFloatProperty("offsety_mid", -side->texOffsetY());
	}
	else
	{
		// Reset overall offsets
		side->setTexOffsetX(0);
		side->setTexOffsetY(0);
	}
}
