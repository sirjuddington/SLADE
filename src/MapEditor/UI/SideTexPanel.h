#pragma once

namespace slade
{
class SideTexCanvas;
class TextureComboBox;

class SideTexPanel : public wxPanel
{
public:
	SideTexPanel(wxWindow* parent, string_view title);
	~SideTexPanel() override = default;

	string texture() const;
	void setTexture(const string& tex);
private:
	void onTextureClicked(wxMouseEvent& e);
	void onTextureChanged(wxCommandEvent& e);

	SideTexCanvas   *canvas_;
	TextureComboBox *combobox_;
};
} // namespace slade
