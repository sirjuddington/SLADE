#pragma once

#include "Utility/StringPair.h"

// Forward declarations
namespace slade
{
namespace game
{
	class Animdefs;
}
class UndoManager;
class PatchTable;
class TextureXList;
struct MapDesc;
} // namespace slade

namespace slade
{
class UnusedTextureCleanup
{
public:
	UnusedTextureCleanup(UndoManager* undo_manager);
	~UnusedTextureCleanup();

	vector<ArchiveEntry*> textureXEntries();

	void open(Archive& archive);

	struct Options
	{
		bool texturex            = true;
		bool zdtextures          = true;
		bool standalone_textures = true;
		bool patches             = true;
		bool flats               = true;
		bool map_mix_tex_flats   = true;
	};
	bool                  findUnusedTextures(const Options& options);
	vector<string>        unusedTextures(const ArchiveEntry* tx_entry) const;
	vector<ArchiveEntry*> unusedStandaloneTextures() const;
	vector<ArchiveEntry*> unusedPatches() const;
	vector<ArchiveEntry*> unusedFlats() const;

	vector<StringPair> texturesInUse() const;
	vector<StringPair> patchesInUse() const;
	vector<StringPair> flatsInUse() const;

	bool removeUnusedTextures(ArchiveEntry* tx_entry, const vector<string>& to_remove) const;
	void removeUnusedTextureEntries(const vector<ArchiveEntry*>& to_remove) const;
	expected<vector<string>, string> removeUnusedPNAMES();
	vector<ArchiveEntry*>            removePatchEntries(const vector<string>& patch_names) const;

private:
	Archive*     archive_      = nullptr;
	UndoManager* undo_manager_ = nullptr;
	Options      options_;

	struct TextureUsageInfo
	{
		enum class UsageType
		{
			Map,
			Animation,
			SkyTexture,
			CTexture,
			PatchTable
		};
		struct UsageSource
		{
			UsageType type;
			string    name;
			int       count = 0;
		};
		vector<UsageSource> usages;

		void   addUsage(UsageType type, const string& source, bool inc_count = true);
		string usedIn() const;
		int    useCount() const;
	};
	using TextureUsageMap = std::map<string, TextureUsageInfo>;
	TextureUsageMap textures_;
	TextureUsageMap patches_;
	TextureUsageMap flats_;

	struct TextureList
	{
		ArchiveEntry*            tx_entry = nullptr;
		unique_ptr<TextureXList> tx_list;
	};
	vector<TextureList>   texturex_;
	vector<ArchiveEntry*> sa_tx_entries_;
	vector<ArchiveEntry*> patch_entries_;
	vector<ArchiveEntry*> flat_entries_;

	ArchiveEntry*          pnames_ = nullptr;
	unique_ptr<PatchTable> patch_table_;
	vector<string>         base_resource_textures_;

	void loadTextureXLists();
	void addNamespaceEntriesToMap(const string& ns, TextureUsageMap& map, vector<ArchiveEntry*>& entries) const;

	void        scanTextureUsage();
	void        scanPatchUsage();
	static void addTextureUsage(
		TextureUsageMap&            usage_map,
		TextureUsageInfo::UsageType type,
		const string&               texture,
		const string&               source,
		bool                        inc_count = true);

	void scanMap(const MapDesc& map);
	void scanMapDoom(const MapDesc& map);
	void scanMapUDMF(const MapDesc& map);
	void scanSidedefs(const ArchiveEntry& entry, const string& map_name);
	void scanSectors(const ArchiveEntry& entry, const string& map_name);
	void addMapTextureUsage(const string& tex_name, const string& map_name, bool tex, bool flat);

	void scanAnimdefs(const ArchiveEntry& entry);
	void scanAnimated(const ArchiveEntry& entry, bool is_default = false);
	void scanSwitches(const ArchiveEntry& entry, bool is_default = false);
	void scanParsedAnimationDefs(const game::Animdefs& animdefs, const string& entry_name);

	void scanMapInfo(const ArchiveEntry& entry);
};
} // namespace slade
