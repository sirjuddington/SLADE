#pragma once

namespace slade
{
class FlatTexCanvas;
class FlatComboBox;

class FlatTexPanel : public wxPanel
{
public:
	FlatTexPanel(wxWindow* parent, string_view title);
	~FlatTexPanel() override = default;

	string texture() const;
	void setTexture(const string& tex);
private:
	void onTextureClicked(wxMouseEvent& e);
	void onTextureChanged(wxCommandEvent& e);

	FlatTexCanvas *canvas_;
	FlatComboBox  *combobox_;
};
} // namespace slade
