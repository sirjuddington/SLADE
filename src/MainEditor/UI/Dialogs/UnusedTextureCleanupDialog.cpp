
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    UnusedTextureCleanupDialog.cpp
// Description: Dialog for the unused texture cleanup feature. Shows scan
//              options on the left with a 'Scan Archive' button. Clicking it
//              will scan the archive for used and unused textures/flats/patches
//              and display them in the results panel on the right.
//              Each unused texture has a checkbox allowing it to be selected
//              for removal (via the 'Remove Selected' button).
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
#include "UnusedTextureCleanupDialog.h"
#include "Archive/ArchiveEntry.h"
#include "General/UndoRedo.h"
#include "MainEditor/UnusedTextureCleanup.h"
#include "UI/Controls/STabCtrl.h"
#include "UI/Dialogs/ExtMessageDialog.h"
#include "UI/Layout.h"
#include "UI/UI.h"
#include "UI/WxUtils.h"
#include "UnusedTexturesModel.h"
#include <fmt/ranges.h>

using namespace slade;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
namespace
{
constexpr int DLG_WIDTH  = 700;
constexpr int DLG_HEIGHT = 500;
} // namespace


// -----------------------------------------------------------------------------
//
// UnusedTextureCleanupDialog Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// UnusedTextureCleanupDialog Class Constructor
// -----------------------------------------------------------------------------
UnusedTextureCleanupDialog::UnusedTextureCleanupDialog(wxWindow* parent, Archive& archive, UndoManager* undo_manager) :
	SDialog{ parent, "Unused Texture Cleanup", "unused_tex_cleanup", DLG_WIDTH, DLG_HEIGHT },
	archive_{ &archive },
	undo_manager_{ undo_manager },
	utc_{ std::make_unique<UnusedTextureCleanup>(undo_manager) }
{
	utc_->open(archive);

	wxutil::setWindowIcon(this, "wrench");

	ui::LayoutHelper lh(this);

	auto sizer = new wxBoxSizer(wxHORIZONTAL);
	SetSizer(sizer);

	// Options
	auto vbox = new wxBoxSizer(wxVERTICAL);
	sizer->Add(vbox, lh.sfWithLargeBorder(0, wxLEFT | wxTOP | wxBOTTOM).Expand());
	vbox->Add(
		new wxStaticText(this, wxID_ANY, wxS("Check for unused textures:")), lh.sfWithBorder(0, wxBOTTOM).Expand());
	vbox->Add(
		cb_texturex_ = new wxCheckBox(this, wxID_ANY, wxS("TEXTURE1/2")),
		lh.sfWithBorder(0, wxLEFT | wxBOTTOM).Expand());
	vbox->Add(
		cb_textures_ = new wxCheckBox(this, wxID_ANY, wxS("ZDoom TEXTURES")),
		lh.sfWithBorder(0, wxLEFT | wxBOTTOM).Expand());
	vbox->Add(
		cb_sa_textures_ = new wxCheckBox(this, wxID_ANY, wxS("Textures Namespace")),
		lh.sfWithBorder(0, wxLEFT | wxBOTTOM).Expand());
	vbox->AddSpacer(lh.pad());
	vbox->Add(
		cb_patches_ = new wxCheckBox(this, wxID_ANY, wxS("Check for unused patches")),
		lh.sfWithBorder(0, wxBOTTOM).Expand());
	vbox->Add(
		cb_flats_ = new wxCheckBox(this, wxID_ANY, wxS("Check for unused flats")),
		lh.sfWithBorder(0, wxBOTTOM).Expand());

	// Scan button
	btn_scan_ = new wxButton(this, wxID_ANY, wxS("Scan Archive"));
	vbox->Add(btn_scan_, lh.sfWithBorder(0, wxTOP).Expand());

	// Unused/Used textures lists
	tabs_ = STabCtrl::createControl(this);
	sizer->Add(tabs_, lh.sfWithLargeBorder(1).Expand());
	tabs_->AddPage(createUnusedTexturesPanel(tabs_, lh), wxS("Unused"));
	tabs_->AddPage(createUsedTexturesPanel(tabs_, lh), wxS("In Use"));

	// Init controls
	cb_texturex_->SetValue(true);
	cb_textures_->SetValue(true);
	cb_sa_textures_->SetValue(true);
	cb_flats_->SetValue(true);
	cb_pnames_->SetValue(true);
	cb_patches_->SetValue(true);
	btn_scan_->SetFocus();

	// Bind events
	btn_scan_->Bind(wxEVT_BUTTON, &UnusedTextureCleanupDialog::onBtnScan, this);
	btn_remove_checked_->Bind(wxEVT_BUTTON, &UnusedTextureCleanupDialog::onBtnRemoveSelected, this);

	SetInitialSize(FromDIP(wxSize(DLG_WIDTH, DLG_HEIGHT)));
	Layout();
	Fit();
	SetMinSize(GetBestSize());
	CenterOnParent();
}

// -----------------------------------------------------------------------------
// UnusedTextureCleanupDialog Class Destructor
// -----------------------------------------------------------------------------
UnusedTextureCleanupDialog::~UnusedTextureCleanupDialog() = default;

// -----------------------------------------------------------------------------
// Creates the panel for the unused textures tab
// -----------------------------------------------------------------------------
wxPanel* UnusedTextureCleanupDialog::createUnusedTexturesPanel(wxWindow* parent, const ui::LayoutHelper& lh)
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto sizer = new wxBoxSizer(wxVERTICAL);
	panel->SetSizer(sizer);

	// Status label
	label_unused_status_ = new wxStaticText(panel, wxID_ANY, wxS("Click 'Scan Archive' to scan for unused textures"));
	sizer->Add(label_unused_status_, lh.sfWithLargeBorder(0, wxLEFT | wxTOP | wxRIGHT).Expand());
	sizer->AddSpacer(lh.pad());

	// Unused textures list
	list_unused_textures_ = new wxDataViewCtrl(
		panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxDV_MULTIPLE | wxDV_NO_HEADER);
	sizer->Add(list_unused_textures_, lh.sfWithLargeBorder(1, wxLEFT | wxBOTTOM | wxRIGHT).Expand());

	// Create & associate model
	wxObjectDataPtr model(new UnusedTexturesModel());
	list_unused_textures_->AssociateModel(model.get());

	// Add columns
	list_unused_textures_->AppendToggleColumn(
		wxS(""), 1, wxDATAVIEW_CELL_ACTIVATABLE, wxCOL_WIDTH_AUTOSIZE, wxALIGN_RIGHT, wxDATAVIEW_COL_RESIZABLE);
	list_unused_textures_->AppendTextColumn(
		wxS("Name"), 0, wxDATAVIEW_CELL_INERT, FromDIP(100), wxALIGN_NOT, wxDATAVIEW_COL_RESIZABLE);

	// Post-removal options
	auto hbox = new wxBoxSizer(wxHORIZONTAL);
	sizer->Add(hbox, lh.sfWithLargeBorder(0, wxLEFT | wxRIGHT | wxBOTTOM).Expand());
	cb_pnames_ = new wxCheckBox(panel, wxID_ANY, wxS("Remove unused PNAMES after removing textures"));
	hbox->Add(cb_pnames_, lh.sfWithBorder(1, wxRIGHT));

	// Remove selected textures button
	btn_remove_checked_ = new wxButton(panel, wxID_ANY, wxS("Remove Selected"));
	btn_remove_checked_->Enable(false);
	hbox->Add(btn_remove_checked_, wxSizerFlags(0).Bottom());

	return panel;
}

// -----------------------------------------------------------------------------
// Creates the panel for the in-use textures tab
// -----------------------------------------------------------------------------
wxPanel* UnusedTextureCleanupDialog::createUsedTexturesPanel(wxWindow* parent, const ui::LayoutHelper& lh)
{
	auto panel = new wxPanel(parent, wxID_ANY);
	auto sizer = new wxBoxSizer(wxVERTICAL);
	panel->SetSizer(sizer);

	list_used_textures_ = new wxDataViewListCtrl(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxDV_SINGLE);
	sizer->Add(list_used_textures_, lh.sfWithLargeBorder(1).Expand());

	list_used_textures_->AppendTextColumn(wxS("Type"));
	list_used_textures_->AppendTextColumn(wxS("Name"));
	list_used_textures_->AppendTextColumn(wxS("Used In"));

	return panel;
}

// -----------------------------------------------------------------------------
// Populates the in-use textures list
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::populateTextureUsageList() const
{
	list_used_textures_->Freeze();

	list_used_textures_->DeleteAllItems();
	wxVector<wxVariant> row;

	// Textures
	for (const auto& [name, usage_info] : utc_->texturesInUse())
	{
		row.clear();
		row.push_back(wxS("Texture"));
		row.push_back(wxString::FromUTF8(name));
		row.push_back(wxString::FromUTF8(usage_info));
		list_used_textures_->AppendItem(row);
	}

	// Patches
	for (const auto& [name, usage_info] : utc_->patchesInUse())
	{
		row.clear();
		row.push_back(wxS("Patch"));
		row.push_back(wxString::FromUTF8(name));
		row.push_back(wxString::FromUTF8(usage_info));
		list_used_textures_->AppendItem(row);
	}

	// Flats
	for (const auto& [name, usage_info] : utc_->flatsInUse())
	{
		row.clear();
		row.push_back(wxS("Flat"));
		row.push_back(wxString::FromUTF8(name));
		row.push_back(wxString::FromUTF8(usage_info));
		list_used_textures_->AppendItem(row);
	}

	list_used_textures_->GetColumn(1)->SetWidth(wxCOL_WIDTH_AUTOSIZE);
	list_used_textures_->Thaw();
}

// -----------------------------------------------------------------------------
// Populates the unused textures list
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::populateUnusedTextureList() const
{
	auto model = static_cast<UnusedTexturesModel*>(list_unused_textures_->GetModel());

	model->clear();

	// TEXTUREx
	if (cb_texturex_->GetValue() || cb_textures_->GetValue())
		for (auto tx_entry : utc_->textureXEntries())
			model->addUnusedCTextures(tx_entry, utc_->unusedTextures(tx_entry));

	// Standalone textures (TX_)
	if (cb_sa_textures_->GetValue())
		model->addUnusedSATextures(utc_->unusedStandaloneTextures());

	// Patches
	if (cb_patches_->GetValue())
		model->addUnusedPatches(utc_->unusedPatches());

	// Flats
	if (cb_flats_->GetValue())
		model->addUnusedFlats(utc_->unusedFlats());

	refreshUnusedTextureList();
}

// -----------------------------------------------------------------------------
// Refreshes the unused textures list
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::refreshUnusedTextureList() const
{
	auto model = static_cast<UnusedTexturesModel*>(list_unused_textures_->GetModel());
	model->Cleared();
	wxutil::expandAll(list_unused_textures_);
	btn_remove_checked_->Enable(!model->empty());
}

// -----------------------------------------------------------------------------
// Updates the unused textures status label
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::updateUnusedStatusLabel() const
{
	if (auto model = static_cast<UnusedTexturesModel*>(list_unused_textures_->GetModel()); model->empty())
	{
		label_unused_status_->SetLabel(wxS("No unused textures found"));
		return;
	}

	// Get unused counts
	unsigned unused_tex = 0;
	for (const auto tx_entry : utc_->textureXEntries())
		unused_tex += utc_->unusedTextures(tx_entry).size();
	unused_tex += utc_->unusedStandaloneTextures().size();
	auto unused_patches = utc_->unusedPatches().size();
	auto unused_flats   = utc_->unusedFlats().size();

	// Build status message for unused textures, patches, and flats
	string status = "Found ";
	if (unused_tex > 0 && (cb_texturex_->GetValue() || cb_textures_->GetValue() || cb_sa_textures_->GetValue()))
		status += fmt::format("{} unused textures", unused_tex);
	if (unused_patches > 0 && cb_patches_->GetValue())
	{
		if (unused_tex > 0 && unused_flats > 0)
			status += ", ";
		else if (unused_tex > 0)
			status += " and ";
		status += fmt::format("{} unused patches", unused_patches);
	}
	if (unused_flats > 0 && cb_flats_->GetValue())
	{
		if (unused_tex > 0 || unused_patches > 0)
			status += " and ";
		status += fmt::format("{} unused flats", unused_flats);
	}

	label_unused_status_->SetLabel(wxString::FromUTF8(status));
}


// -----------------------------------------------------------------------------
//
// UnusedTextureCleanupDialog Events
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Called when the Scan Archive button is clicked
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::onBtnScan(wxCommandEvent& event)
{
	ui::showSplash("Scanning texture usage...", true);

	utc_->findUnusedTextures(
		{ .texturex            = cb_texturex_->GetValue(),
		  .zdtextures          = cb_textures_->GetValue(),
		  .standalone_textures = cb_sa_textures_->GetValue(),
		  .patches             = cb_patches_->GetValue(),
		  .flats               = cb_flats_->GetValue() });

	populateUnusedTextureList();
	populateTextureUsageList();

	ui::hideSplash();

	// Check if we found any unused textures
	if (auto model = static_cast<UnusedTexturesModel*>(list_unused_textures_->GetModel()); model->empty())
	{
		// None found, show message and switch to the used textures tab
		wxMessageBox(wxS("No unused textures were found"), wxS("Unused Texture Cleanup"), wxOK | wxICON_INFORMATION);
		tabs_->SetSelection(1);
	}

	updateUnusedStatusLabel();
}

// -----------------------------------------------------------------------------
// Called when the Remove Selected button is clicked
// -----------------------------------------------------------------------------
void UnusedTextureCleanupDialog::onBtnRemoveSelected(wxCommandEvent& event)
{
	auto model = static_cast<UnusedTexturesModel*>(list_unused_textures_->GetModel());

	if (!model->hasCheckedItems())
	{
		wxMessageBox(wxS("Nothing selected for removal"), wxS("Unused Texture Cleanup"), wxOK | wxICON_INFORMATION);
		return;
	}

	vector<string> log;

	if (undo_manager_)
		undo_manager_->beginRecord("Unused Texture Cleanup");

	// TEXTUREx
	for (const auto tx_entry : utc_->textureXEntries())
	{
		auto to_remove = model->texturesToRemove(tx_entry);
		if (to_remove.empty())
			continue;

		if (utc_->removeUnusedTextures(tx_entry, to_remove))
			log.push_back(fmt::format("Removed {} unused textures from {}", to_remove.size(), tx_entry->name()));
		else
			log.push_back(fmt::format("Failed to remove unused textures from {}", tx_entry->name()));
	}

	// Standalone textures
	if (auto to_remove = model->standaloneTexturesToRemove(); !to_remove.empty())
	{
		utc_->removeUnusedTextureEntries(to_remove);
		log.push_back(fmt::format("Removed {} unused standalone textures", to_remove.size()));
	}

	// Patches
	if (auto to_remove = model->patchesToRemove(); !to_remove.empty())
	{
		utc_->removeUnusedTextureEntries(to_remove);
		log.push_back(fmt::format("Removed {} unused patches", to_remove.size()));
	}

	// Flats
	if (auto to_remove = model->flatsToRemove(); !to_remove.empty())
	{
		utc_->removeUnusedTextureEntries(to_remove);
		log.push_back(fmt::format("Removed {} unused flats", to_remove.size()));
	}

	// Remove unused PNAMES if selected
	bool pnames_removed = false;
	if (cb_pnames_->GetValue())
	{
		if (auto removed = utc_->removeUnusedPNAMES(); !removed)
			log.push_back("Unable to remove unused PNAMES: " + removed.error());
		else
		{
			pnames_removed = !removed.value().empty();
			log.push_back(fmt::format("Removed {} unused PNAMES", removed.value().size()));
		}
	}

	if (undo_manager_)
		undo_manager_->endRecord(true);

	ExtMessageDialog dlg(this, "Unused Texture Cleanup");
	dlg.setMessage("Unused texture cleanup successful, see details below:");
	dlg.setExt(fmt::format("{}", fmt::join(log, "\n")));
	dlg.ShowModal();

	// Clear unused textures list of ticked items
	model->removeCheckedItems();

	// If we removed any PNAMES entries, prompt to re-scan for unused patches
	if (pnames_removed)
	{
		if (wxMessageBox(
				wxS("Unused PNAMES were removed. Do you want to re-scan for unused patch entries?"),
				wxS("Unused Texture Cleanup"),
				wxYES_NO | wxICON_QUESTION)
			== wxYES)
		{
			if (utc_->findUnusedTextures({ .patches_only = true }))
			{
				wxMessageBox(
					WX_FMT("Found {} unused patch entries.", utc_->unusedPatches().size()),
					wxS("Unused Texture Cleanup"),
					wxOK | wxICON_INFORMATION);
				populateUnusedTextureList();
			}
			else
				wxMessageBox(
					wxS("No unused patch entries found."), wxS("Unused Texture Cleanup"), wxOK | wxICON_INFORMATION);
		}
	}
	else
		refreshUnusedTextureList();

	updateUnusedStatusLabel();
}
