#pragma once

#include "PropsPanelBase.h"
#include "UI/Controls/STabCtrl.h"

namespace slade
{
class FlatTexPanel;
class SectorSpecialPanel;
class MapObjectPropsPanel;
class NumberTextCtrl;

class SectorPropsPanel : public PropsPanelBase
{
public:
	SectorPropsPanel(wxWindow* parent);
	~SectorPropsPanel() override = default;

	void openObjects(vector<MapObject*>& objects) override;
	void applyChanges() override;

private:
	TabControl*          stc_tabs_            = nullptr;
	SectorSpecialPanel*  panel_special_       = nullptr;
	wxCheckBox*          cb_override_special_ = nullptr;
	MapObjectPropsPanel* mopp_all_props_      = nullptr;
	FlatTexPanel*        ftp_floor_           = nullptr;
	FlatTexPanel*        ftp_ceiling_         = nullptr;
	NumberTextCtrl*      text_height_floor_   = nullptr;
	NumberTextCtrl*      text_height_ceiling_ = nullptr;
	NumberTextCtrl*      text_light_          = nullptr;
	NumberTextCtrl*      text_tag_            = nullptr;
	wxButton*            btn_new_tag_         = nullptr;

	wxPanel* setupGeneralPanel();
	wxPanel* setupSpecialPanel();

	// Events
	void onBtnNewTag(wxCommandEvent& e);
};
} // namespace slade
