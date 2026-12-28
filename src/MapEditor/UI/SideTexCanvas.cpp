
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    SideTexCanvas.cpp
// Description: Generic Canvas for displaying textures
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
#include "SideTexCanvas.h"
#include "Game/Configuration.h"
#include "MapEditor/MapEditor.h"
#include "MapEditor/MapTextureManager.h"
#include "OpenGL/Draw2D.h"
#include "OpenGL/GLTexture.h"
#include "UI/Canvas/GL/GLCanvas.h"
#include "Utility/StringUtils.h"

using namespace slade;


// -----------------------------------------------------------------------------
// SideTexCanvas Class Methods
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// SideTexCanvas Constructor
// -----------------------------------------------------------------------------
SideTexCanvas::SideTexCanvas(wxWindow* parent, string_view title) : GLCanvas(parent, BGStyle::Checkered), title_{ title }
{
	wxWindow::SetWindowStyleFlag(wxBORDER_SIMPLE);
	SetInitialSize(FromDIP(wxSize(136, 136)));
}

// -----------------------------------------------------------------------------
// Sets the texture to display
// -----------------------------------------------------------------------------
void SideTexCanvas::setTexture(const string& tex)
{
	texname_ = tex;
	texture_ = 0;

	Update();
	Refresh();
}

// -----------------------------------------------------------------------------
// Draws the canvas content
// -----------------------------------------------------------------------------
void SideTexCanvas::draw()
{
	gl::draw2d::Context dc(&view_);

	// Load texture if needed
	if (!texture_ && !(texname_.empty() || texname_ == "-"))
	{
		auto& texture = mapeditor::textureManager().texture(
			texname_, game::configuration().featureSupported(game::Feature::MixTexFlats));

		texture_ = texture.gl_id;
	}

	// Draw texture
	if (texture_ && texture_ != gl::Texture::missingTexture())
	{
		dc.texture = texture_;
		dc.drawTextureWithin({ 0.0f, 0.0f, dc.viewSize().x, dc.viewSize().y }, 0.0f, 100.0f);
	}
	else if (texture_ == gl::Texture::missingTexture())
	{
		// Draw unknown icon
		dc.texture = mapeditor::textureManager().editorImage("thing/unknown").gl_id;
		dc.colour.set(180, 0, 0);
		dc.drawTextureWithin({ 0.0f, 0.0f, dc.viewSize().x, dc.viewSize().y }, 0.0f, 0.25f);
	}

	// Draw title
	if (!title_.empty())
	{
		dc.colour.set(255, 255, 255);
		dc.outline_colour.set(0, 0, 0);
		dc.text_alignment = gl::draw2d::Align::Center;
		dc.text_style     = gl::draw2d::TextStyle::Outline;
		dc.font           = gl::draw2d::Font::Condensed;
		dc.drawText(title_, { dc.viewSize().x * 0.5f, 2.0f });
	}
}
