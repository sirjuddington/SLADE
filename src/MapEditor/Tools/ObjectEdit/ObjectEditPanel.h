#pragma once

namespace slade
{
namespace mapeditor
{
	class ObjectEditController;
	class ObjectEditGroup;
} // namespace mapeditor

class ObjectEditPanel : public wxPanel
{
public:
	ObjectEditPanel(wxWindow* parent, mapeditor::ObjectEditController& controller);
	~ObjectEditPanel() override = default;

	void init(const mapeditor::ObjectEditGroup* group);
	void update(const mapeditor::ObjectEditGroup* group) const;

	bool Show(bool show) override;

private:
	mapeditor::ObjectEditController* controller_ = nullptr;

	wxTextCtrl* text_xoff_      = nullptr;
	wxTextCtrl* text_yoff_      = nullptr;
	wxTextCtrl* text_scalex_    = nullptr;
	wxTextCtrl* text_scaley_    = nullptr;
	wxComboBox* combo_rotation_ = nullptr;
	wxButton*   btn_preview_    = nullptr;
	wxCheckBox* cb_mirror_x_    = nullptr;
	wxCheckBox* cb_mirror_y_    = nullptr;

	double old_x_      = 0;
	double old_y_      = 0;
	double old_width_  = 0;
	double old_height_ = 0;

	sigslot::scoped_connection sc_config_changed_;

	void setupLayout();
	void onBtnPreviewClicked(wxCommandEvent& e);
};
} // namespace slade
