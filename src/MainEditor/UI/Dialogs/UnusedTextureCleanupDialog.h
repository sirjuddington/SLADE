#pragma once

#include "UI/Controls/STabCtrl.h"
#include "UI/SDialog.h"

// Forward declarations
namespace slade
{
class UndoManager;
class UnusedTextureCleanup;
class UnusedTexturesModel;
} // namespace slade
namespace slade::ui
{
class SDataViewCtrl;
class LayoutHelper;
} // namespace slade::ui

namespace slade
{
class UnusedTextureCleanupDialog : public SDialog
{
public:
	UnusedTextureCleanupDialog(wxWindow* parent, Archive& archive, UndoManager* undo_manager);
	~UnusedTextureCleanupDialog() override;

private:
	Archive*                         archive_      = nullptr;
	UndoManager*                     undo_manager_ = nullptr;
	unique_ptr<UnusedTextureCleanup> utc_;

	wxCheckBox* cb_texturex_       = nullptr; // Remove unused TEXTURE1/2 textures
	wxCheckBox* cb_textures_       = nullptr; // Remove unused TEXTURES textures
	wxCheckBox* cb_sa_textures_    = nullptr; // Remove unused standalone textures (TX_)
	wxCheckBox* cb_patches_        = nullptr; // Remove unused patch gfx entries
	wxCheckBox* cb_flats_          = nullptr; // Remove unused flats
	wxCheckBox* cb_pnames_         = nullptr; // Remove unused PNAMES entries
	wxCheckBox* cb_pnames_patches_ = nullptr; // Remove associated patch entries with PNAMES
	wxButton*   btn_scan_          = nullptr;

	TabControl*         tabs_                 = nullptr;
	wxStaticText*       label_unused_status_  = nullptr;
	wxDataViewCtrl*     list_unused_textures_ = nullptr;
	wxDataViewListCtrl* list_used_textures_   = nullptr;
	wxButton*           btn_remove_checked_   = nullptr;

	wxPanel* createUnusedTexturesPanel(wxWindow* parent, const ui::LayoutHelper& lh);
	wxPanel* createUsedTexturesPanel(wxWindow* parent, const ui::LayoutHelper& lh);

	void populateTextureUsageList() const;
	void populateUnusedTextureList() const;
	void refreshUnusedTextureList() const;
	void updateUnusedStatusLabel() const;

	// Events
	void onBtnScan(wxCommandEvent& event);
	void onBtnRemoveSelected(wxCommandEvent& event);
};
} // namespace slade
