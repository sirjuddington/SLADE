#pragma once

namespace slade
{
class NumberTextCtrl;
class SideTexPanel;

class SidePropsPanel : public wxPanel
{
public:
	SidePropsPanel(wxWindow* parent);
	~SidePropsPanel() override = default;

	void openSides(const vector<MapSide*>& sides) const;
	void applyTo(const vector<MapSide*>& sides) const;

private:
	SideTexPanel*    stp_lower_    = nullptr;
	SideTexPanel*    stp_middle_   = nullptr;
	SideTexPanel*    stp_upper_    = nullptr;
	NumberTextCtrl*  text_offsetx_ = nullptr;
	NumberTextCtrl*  text_offsety_ = nullptr;
};
} // namespace slade
