
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    SideTexPanel.cpp
// Description: Generic panel for selection of side textures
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
#include "SideTexPanel.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/UI/Dialogs/MapTextureBrowser.h"
#include "SideTexCanvas.h"
#include "TextureComboBox.h"
#include "UI/Browser/BrowserItem.h"
#include "UI/Layout.h"

using namespace slade;


// -----------------------------------------------------------------------------
// SideTexPanel Class Methods
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// SideTexPanel Constructor
// -----------------------------------------------------------------------------
SideTexPanel::SideTexPanel(wxWindow* parent, string_view title): wxPanel(parent)
{
	auto lh     = ui::LayoutHelper(this);
	auto sizer  = new wxBoxSizer(wxVERTICAL);
	SetSizer(sizer);

	sizer->Add(canvas_ = new SideTexCanvas(this, title), 1, wxEXPAND);
	sizer->Add(combobox_ = new TextureComboBox(this), 0, wxEXPAND);

	canvas_->Bind(wxEVT_LEFT_DOWN, &SideTexPanel::onTextureClicked, this);
	combobox_->Bind(wxEVT_TEXT, &SideTexPanel::onTextureChanged, this);
#ifdef __WXOSX__
	combobox_->Bind(wxEVT_COMBOBOX, &SideTexPanel::onTextureChanged, this);
#endif
}


// -----------------------------------------------------------------------------
// Get the name of the currently selected texture
// -----------------------------------------------------------------------------
string SideTexPanel::texture() const
{
	return canvas_->texName();
}

// -----------------------------------------------------------------------------
// Set the texture
// -----------------------------------------------------------------------------
void SideTexPanel::setTexture(const string& tex)
{
	canvas_->setTexture(tex);
	combobox_->SetValue(wxString::FromUTF8(tex));
}


// -----------------------------------------------------------------------------
// Called when a texture name is changed
// -----------------------------------------------------------------------------
void SideTexPanel::onTextureChanged(wxCommandEvent& e)
{
	canvas_->setTexture(combobox_->GetValue().utf8_string());
	e.Skip();
}


// -----------------------------------------------------------------------------
// Called when a texture canvas is clicked
// -----------------------------------------------------------------------------
void SideTexPanel::onTextureClicked(wxMouseEvent& e)
{
	// Browse
	MapTextureBrowser browser(this, mapeditor::TextureType::Texture, canvas_->texName(), &(mapeditor::editContext().map()));
	if (browser.ShowModal() == wxID_OK && browser.selectedItem())
		combobox_->SetValue(wxString::FromUTF8(browser.selectedItem()->name()));
}
