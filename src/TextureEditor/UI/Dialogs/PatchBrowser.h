#pragma once

#include "UI/Browser/BrowserWindow.h"

namespace slade
{
class TextureXList;
class PatchTable;
} // namespace slade

namespace slade::texeditor
{
class PatchBrowser : public BrowserWindow
{
public:
	PatchBrowser(wxWindow* parent);
	~PatchBrowser() override = default;

	bool openPatchTable(PatchTable* table);
	bool openArchive(Archive* archive, const vector<const TextureXList*>& texture_lists);
	int  selectedPatch() const;
	void selectPatch(int pt_index);
	void selectPatch(string_view name);
	void setFullPath(bool enabled) { full_path_ = enabled; }

private:
	PatchTable* patch_table_ = nullptr;
	bool        full_path_   = false; // Texture definition format supports full path texture and/or patch names

	bool openTextureXList(const TextureXList* texturex, Archive* parent);

	// Signal connections
	sigslot::scoped_connection sc_palette_changed_;
};
} // namespace slade::texeditor
