
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         https://slade.mancubus.net
// Filename:    DoorMakerDialog.cpp
// Description: A dialog that allows simple creation of doors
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
#include "DoorMakerDialog.h"
#include "MapEditor/UI/FlatTexPanel.h"
#include "MapEditor/UI/SideTexPanel.h"
#include "UI/Layout.h"

using namespace slade;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
EXTERN_CVAR(String, door_texture_door)
EXTERN_CVAR(String, door_texture_frame)
EXTERN_CVAR(String, door_flat_ceiling)
EXTERN_CVAR(String, door_flat_floor)
EXTERN_CVAR(Bool, door_reset_texture_offsets)
EXTERN_CVAR(Bool, door_apply_actions)
EXTERN_CVAR(Bool, door_apply_tag)

// -----------------------------------------------------------------------------
//
// DoorMakerDialog Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// DoorMakerDialog class constructor
// -----------------------------------------------------------------------------
DoorMakerDialog::DoorMakerDialog(wxWindow* parent) :
	SDialog{ parent, "Make Door from Sector(s)", "doormaker", 400, 500 }
{
	// Create controls
	stp_door_    = new SideTexPanel(this, "Door:");
	stp_frame_   = new SideTexPanel(this, "Frame:");
	ftp_ceiling_ = new FlatTexPanel(this, "Ceiling:");
	ftp_floor_   = new FlatTexPanel(this, "Floor:");

	cb_reset_offsets_ = new wxCheckBox(this, wxID_ANY, wxS("Reset texture offsets"));
	cb_apply_actions_ = new wxCheckBox(this, wxID_ANY, wxS("Apply actions"));
	cb_apply_tag_     = new wxCheckBox(this, wxID_ANY, wxS("Apply tag"));

	// Layout the dialog
	auto lh    = ui::LayoutHelper(this);
	auto sizer = new wxBoxSizer(wxVERTICAL);
	SetSizer(sizer);

	// Add texture controls
	auto tex_sizer = new wxGridSizer(2, lh.pad(), lh.pad());
	sizer->Add(tex_sizer, lh.sfWithBorder(1, wxLEFT | wxRIGHT | wxBOTTOM).Expand());
	tex_sizer->Add(stp_door_, 1, wxALIGN_CENTER);
	tex_sizer->Add(stp_frame_, 1, wxALIGN_CENTER);
	tex_sizer->Add(ftp_ceiling_, 1, wxALIGN_CENTER);
	tex_sizer->Add(ftp_floor_, 1, wxALIGN_CENTER);

	// Add specials controls
	auto ctrl_sizer = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(ctrl_sizer, lh.sfWithBorder(0, wxLEFT | wxRIGHT | wxBOTTOM).Expand());
	ctrl_sizer->Add(cb_reset_offsets_);
	ctrl_sizer->Add(cb_apply_actions_);
	ctrl_sizer->Add(cb_apply_tag_);

	// Add buttons
	sizer->AddSpacer(lh.pad());
	sizer->Add(CreateButtonSizer(wxOK | wxCANCEL), lh.sfWithLargeBorder(0, wxLEFT | wxRIGHT | wxBOTTOM).Expand());

	// Init
	SetSizerAndFit(sizer);
	CenterOnParent();
}

// -----------------------------------------------------------------------------
// Load control data from configuration variables
// -----------------------------------------------------------------------------
bool DoorMakerDialog::TransferDataToWindow()
{
	stp_door_->setTexture(door_texture_door);
	stp_frame_->setTexture(door_texture_frame);
	ftp_ceiling_->setTexture(door_flat_ceiling);
	ftp_floor_->setTexture(door_flat_floor);

	cb_reset_offsets_->SetValue(door_reset_texture_offsets);
	cb_apply_actions_->SetValue(door_apply_actions);
	cb_apply_tag_->SetValue(door_apply_tag);
	return SDialog::TransferDataToWindow();
}

// -----------------------------------------------------------------------------
// Store control data to configuration variables
// -----------------------------------------------------------------------------
bool DoorMakerDialog::TransferDataFromWindow()
{
	door_texture_door          = stp_door_->texture();
	door_texture_frame         = stp_frame_->texture();
	door_flat_ceiling          = ftp_ceiling_->texture();
	door_flat_floor            = ftp_floor_->texture();
	door_reset_texture_offsets = cb_reset_offsets_->GetValue();
	door_apply_actions         = cb_apply_actions_->GetValue();
	door_apply_tag             = cb_apply_tag_->GetValue();

	return SDialog::TransferDataFromWindow();
}
