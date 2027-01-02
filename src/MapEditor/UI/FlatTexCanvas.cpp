
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    FlatTexCanvas.cpp
// Description: Generic Canvas for displaying flats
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
#include "FlatTexCanvas.h"
#include "Game/Configuration.h"
#include "MapEditor/MapEditor.h"
#include "MapEditor/MapTextureManager.h"
#include "Utility/StringUtils.h"

using namespace slade;


// -----------------------------------------------------------------------------
// FlatTexCanvas Class Methods
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// FlatTexCanvas class constructor
// -----------------------------------------------------------------------------
FlatTexCanvas::FlatTexCanvas(wxWindow* parent, string_view title) : AbstractTexCanvas(parent, title)
{
}

// -----------------------------------------------------------------------------
// Loads the texture to display
// -----------------------------------------------------------------------------
unsigned FlatTexCanvas::loadTexture(const string& name)
{
	return mapeditor::textureManager()
					   .flat(name, game::configuration().featureSupported(game::Feature::MixTexFlats))
					   .gl_id;;
}
