#pragma once

class wxBoxSizer;

namespace slade
{
class CurveToolPanel : public wxPanel
{
public:
	explicit CurveToolPanel(wxWindow* parent);
	~CurveToolPanel() override = default;

	bool Show(bool show = true) override;
private:
	void OnChanged(wxCommandEvent&);
	void OnShapeChanged(wxCommandEvent&);
	void LoadValues();
	void StoreValues();

	void showOptions(bool is_circular);

	wxBoxSizer* sizer_main_;
	wxCheckBox* check_flip_;
	wxSpinCtrl* split_count_;
	wxTextCtrl* text_angle_;
	wxChoice*   choice_shape_;
	wxPanel*    panel_distance_;
	wxTextCtrl* text_distance_;
};
} // namespace slade
