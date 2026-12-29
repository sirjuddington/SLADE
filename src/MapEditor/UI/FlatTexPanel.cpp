
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    FlatTexPanel.cpp
// Description: Generic panel for selection of flats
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
#include "FlatTexPanel.h"
#include "FlatComboBox.h"
#include "FlatTexCanvas.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/UI/Dialogs/MapTextureBrowser.h"
#include "UI/Browser/BrowserItem.h"
#include "UI/Layout.h"

using namespace slade;


// -----------------------------------------------------------------------------
// FlatTexPanel Class Methods
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// FlatTexPanel Constructor
// -----------------------------------------------------------------------------
FlatTexPanel::FlatTexPanel(wxWindow* parent, string title) : wxPanel(parent)
{
	auto lh    = ui::LayoutHelper(this);
	auto sizer = new wxBoxSizer(wxVERTICAL);
	SetSizer(sizer);

	sizer->Add(canvas_ = new FlatTexCanvas(this), 0, wxCENTER);
	sizer->Add(new wxStaticText(this, -1, wxString::FromUTF8(title)), 0, wxEXPAND);
	sizer->Add(combobox_ = new FlatComboBox(this), 0, wxEXPAND);

	canvas_->Bind(wxEVT_LEFT_DOWN, &FlatTexPanel::onTextureClicked, this);
	combobox_->Bind(wxEVT_TEXT, &FlatTexPanel::onTextureChanged, this);
#ifdef __WXOSX__
	combobox_->Bind(wxEVT_COMBOBOX, &FlatTexPanel::onTextureChanged, this);
#endif
}


// -----------------------------------------------------------------------------
// Get the name of the currently selected texture
// -----------------------------------------------------------------------------
string FlatTexPanel::texture() const
{
	return canvas_->texName();
}

// -----------------------------------------------------------------------------
// Set the texture
// -----------------------------------------------------------------------------
void FlatTexPanel::setTexture(const string& tex)
{
	canvas_->setTexture(tex);
	combobox_->SetValue(wxString::FromUTF8(tex));
}


// -----------------------------------------------------------------------------
// Called when a texture name is changed
// -----------------------------------------------------------------------------
void FlatTexPanel::onTextureChanged(wxCommandEvent& e)
{
	canvas_->setTexture(combobox_->GetValue().utf8_string());
	e.Skip();
}


// -----------------------------------------------------------------------------
// Called when a texture canvas is clicked
// -----------------------------------------------------------------------------
void FlatTexPanel::onTextureClicked(wxMouseEvent& e)
{
	// Browse
	MapTextureBrowser browser(
		this, mapeditor::TextureType::Flat, canvas_->texName(), &(mapeditor::editContext().map()));
	if (browser.ShowModal() == wxID_OK && browser.selectedItem())
		combobox_->SetValue(wxString::FromUTF8(browser.selectedItem()->name()));
}
