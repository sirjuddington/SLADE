#pragma once

class wxBoxSizer;
#include "thirdparty/sigslot/signal.hpp"

namespace slade
{
	namespace mapeditor {
		class CurveToolController;
	} // namespace slade::mapeditor
class CurveToolPanel : public wxPanel
{
public:
	explicit CurveToolPanel(wxWindow* parent, mapeditor::CurveToolController* tool);
	~CurveToolPanel() override = default;

	bool Show(bool show = true) override;
private:
	void onChanged(wxCommandEvent&);
	void onShapeChanged(wxCommandEvent&);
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

	sigslot::scoped_connection config_connection_;
};
} // namespace slade
