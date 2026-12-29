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
#include "MapEditor/MapEditContext.h"
#include "SLADEMap/MapObject/MapSector.h"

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
	// TODO
	return false;
}

// -----------------------------------------------------------------------------
// Make the doors
// -----------------------------------------------------------------------------
void DoorMaker::makeDoors()
{
	// TODO
}
