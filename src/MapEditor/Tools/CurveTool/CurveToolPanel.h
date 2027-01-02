#pragma once

class wxBoxSizer;

namespace slade
{
namespace mapeditor
{
	class CurveToolController;
} // namespace mapeditor

class CurveToolPanel : public wxPanel
{
public:
	explicit CurveToolPanel(wxWindow* parent, mapeditor::CurveToolController* tool);
	~CurveToolPanel() override = default;

	bool Show(bool show = true) override;

private:
	mapeditor::CurveToolController* controller_ = nullptr;
	sigslot::scoped_connection      config_connection_;

	wxBoxSizer* sizer_main_     = nullptr;
	wxCheckBox* check_flip_     = nullptr;
	wxSpinCtrl* split_count_    = nullptr;
	wxTextCtrl* text_angle_     = nullptr;
	wxChoice*   choice_shape_   = nullptr;
	wxPanel*    panel_distance_ = nullptr;
	wxTextCtrl* text_distance_  = nullptr;

	void onChanged(wxCommandEvent&);
	void onShapeChanged(wxCommandEvent&);
	void loadValues() const;
	void storeValues() const;

	void showOptions(bool is_circular);
};
} // namespace slade
