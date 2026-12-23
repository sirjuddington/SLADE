#pragma once

namespace slade
{
class UnusedTexturesModel : public wxDataViewModel
{
public:
	enum class Column : u8
	{
		Name = 0,
		Remove,

		Count
	};

	UnusedTexturesModel()           = default;
	~UnusedTexturesModel() override = default;

	bool empty() const;
	bool hasCheckedItems() const;
	void clear();

	void addUnusedCTextures(const ArchiveEntry* texturex, const vector<string>& unused_tex);
	void addUnusedSATextures(const vector<ArchiveEntry*>& unused_tex);
	void addUnusedFlats(const vector<ArchiveEntry*>& unused_tex);
	void addUnusedPatches(const vector<ArchiveEntry*>& unused_tex);

	vector<string>        texturesToRemove(const ArchiveEntry* texturex) const;
	vector<ArchiveEntry*> standaloneTexturesToRemove() const;
	vector<ArchiveEntry*> flatsToRemove() const;
	vector<ArchiveEntry*> patchesToRemove() const;

	void removeCheckedItems();

private:
	struct UnusedTexture
	{
		enum class Type
		{
			TextureX,
			CTexture,
			StandaloneTexture,
			Flat,
			Patch
		};

		Type                type;
		string              name;
		unsigned            index;
		const ArchiveEntry* source = nullptr;
		bool                remove = true;
	};
	vector<UnusedTexture> unused_tex_;

	// wxDataViewModel
	unsigned int   GetColumnCount() const override { return static_cast<unsigned int>(Column::Count); }
	bool           HasValue(const wxDataViewItem& item, unsigned col) const override { return true; }
	void           GetValue(wxVariant& variant, const wxDataViewItem& item, unsigned int col) const override;
	bool           GetAttr(const wxDataViewItem& item, unsigned int col, wxDataViewItemAttr& attr) const override;
	bool           SetValue(const wxVariant& variant, const wxDataViewItem& item, unsigned int col) override;
	wxDataViewItem GetParent(const wxDataViewItem& item) const override;
	bool           IsContainer(const wxDataViewItem& item) const override;
	unsigned int   GetChildren(const wxDataViewItem& item, wxDataViewItemArray& children) const override;
	bool           IsListModel() const override { return false; }
	bool           HasDefaultCompare() const override { return true; }
	// int Compare(const wxDataViewItem& item1, const wxDataViewItem& item2, unsigned int column, bool ascending)
	//	const override;
};
} // namespace slade
