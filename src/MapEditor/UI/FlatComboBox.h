#pragma once

namespace slade
{
class FlatComboBox : public wxComboBox
{
public:
	FlatComboBox(wxWindow* parent);
	~FlatComboBox() override = default;

private:
	bool list_down_ = false;

	void onDropDown(wxCommandEvent& e);
	void onCloseUp(wxCommandEvent& e);
	void onKeyDown(wxKeyEvent& e);
};

} // namespace slade
