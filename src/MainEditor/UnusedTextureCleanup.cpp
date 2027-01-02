
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2027 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    UnusedTextureCleanup.cpp
// Description: Handles the detection and removal of unused textures, patches,
//              and flats within an archive. Usage is determined from maps,
//              animations (ANIMDEFS/ANIMATED/SWITCHES) and *MAPINFO entries.
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
// more details.
//
// You should have received a copy of the GNU General Public License along with
// this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA  02110 - 1301, USA.
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
//
// Includes
//
// -----------------------------------------------------------------------------
#include "Main.h"
#include "UnusedTextureCleanup.h"
#include "App.h"
#include "Archive/Archive.h"
#include "Archive/ArchiveEntry.h"
#include "Archive/ArchiveFormat.h"
#include "Archive/ArchiveManager.h"
#include "Archive/EntryType/EntryType.h"
#include "Archive/MapDesc.h"
#include "Game/Animdefs.h"
#include "Game/MapInfo.h"
#include "General/ResourceManager.h"
#include "General/UndoRedo.h"
#include "General/UndoSteps/EntryDataUS.h"
#include "Graphics/CTexture/CTexture.h"
#include "Graphics/CTexture/PatchTable.h"
#include "Graphics/CTexture/TextureXList.h"
#include "SLADEMap/MapFormat/DoomMapFormat.h"
#include "UI/UI.h"
#include "Utility/StringUtils.h"
#include "Utility/Tokenizer.h"
#include "Utility/Vector.h"

using namespace slade;


// -----------------------------------------------------------------------------
//
// UnusedTextureCleanup::TextureUsageInfo Struct Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Adds a usage of [type] for the given [source].
// If [inc_count] is true, the usage count for the source will be incremented,
// otherwise it will stay at 1.
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::TextureUsageInfo::addUsage(UsageType type, const string& source, bool inc_count)
{
	// Check for matching usage source
	for (auto& usage : usages)
	{
		if (usage.type == type && usage.name == source)
		{
			// Increment usage count for the source if specified
			if (inc_count)
				usage.count++;

			return;
		}
	}

	// New usage source
	usages.push_back({ .type = type, .name = source, .count = 1 });
}

// -----------------------------------------------------------------------------
// Returns a string listing all sources where this texture is used
// -----------------------------------------------------------------------------
string UnusedTextureCleanup::TextureUsageInfo::usedIn() const
{
	string used_in;
	for (const auto& usage_source : usages)
	{
		if (!used_in.empty())
			used_in += ", ";

		if (usage_source.count > 1)
			used_in += fmt::format("{} ({}x)", usage_source.name, usage_source.count);
		else
			used_in += usage_source.name;
	}
	return used_in;
}

// -----------------------------------------------------------------------------
// Returns the total usage count for this texture
// -----------------------------------------------------------------------------
int UnusedTextureCleanup::TextureUsageInfo::useCount() const
{
	int count = 0;
	for (const auto& usage_source : usages)
		count += usage_source.count;
	return count;
}


// -----------------------------------------------------------------------------
//
// UnusedTextureCleanup Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// UnusedTextureCleanup Class Constructor
// -----------------------------------------------------------------------------
UnusedTextureCleanup::UnusedTextureCleanup(UndoManager* undo_manager) : undo_manager_(undo_manager) {}

// -----------------------------------------------------------------------------
// UnusedTextureCleanup Class Destructor
// -----------------------------------------------------------------------------
UnusedTextureCleanup::~UnusedTextureCleanup() = default;

// -----------------------------------------------------------------------------
// Returns a vector of all TEXTUREx entries in the open archive
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTextureCleanup::textureXEntries()
{
	vector<ArchiveEntry*> result;
	for (const auto& [tx_entry, tx_list] : texturex_)
		if (tx_entry)
			result.push_back(tx_entry);
	return result;
}

// -----------------------------------------------------------------------------
// Opens [archive] for unused texture cleanup
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::open(Archive& archive)
{
	archive_ = &archive;
	loadTextureXLists();
}

// -----------------------------------------------------------------------------
// Finds all unused textures, patches, and flats based on the given [options].
// Returns true if any unused items were found
// -----------------------------------------------------------------------------
bool UnusedTextureCleanup::findUnusedTextures(const Options& options)
{
	textures_.clear();
	patches_.clear();
	flats_.clear();
	options_ = options;

	// Add all TEXTUREx and ZDoom TEXTURES to textures map
	// (if enabled in options)
	if ((options.texturex || options.zdtextures))
	{
		for (const auto& tex_list : texturex_)
		{
			if (!options.texturex && tex_list.tx_entry->typeId() == "texturex")
				continue;
			if (!options.zdtextures && tex_list.tx_entry->typeId() == "zdtextures")
				continue;

			for (const auto& tex : tex_list.tx_list->textures())
				if (auto name_upper = strutil::upper(tex->name()); !vectorContains(base_resource_textures_, name_upper))
					textures_.insert({ name_upper, TextureUsageInfo() });
		}
	}

	// Add all standalone textures (TX_/textures namespace) to textures map
	// (if enabled in options)
	if (options.standalone_textures)
		addNamespaceEntriesToMap("textures", textures_, sa_tx_entries_);

	// Add all patches (in P_/patches namespace) to patches map
	// (if enabled in options)
	if (options.patches)
		addNamespaceEntriesToMap("patches", patches_, patch_entries_);

	// Add all flats (in F_/flats namespace) to flats map
	// (if enabled in options)
	if (options.flats)
		addNamespaceEntriesToMap("flats", flats_, flat_entries_);

	// Scan all texture/patch/flat usage depending on options
	scanTextureUsage();
	if (options.patches)
		scanPatchUsage();

	// Check for any unused textures
	for (const auto& tex : textures_ | std::views::values)
		if (tex.useCount() == 0)
			return true;

	// Check for any unused patches
	for (const auto& patch : patches_ | std::views::values)
		if (patch.useCount() == 0)
			return true;

	// Check for any unused flats
	for (const auto& flat : flats_ | std::views::values)
		if (flat.useCount() == 0)
			return true;

	// No unused textures
	return false;
}

// -----------------------------------------------------------------------------
// Returns the names of all unused textures in the given TEXTUREx entry
// -----------------------------------------------------------------------------
vector<string> UnusedTextureCleanup::unusedTextures(const ArchiveEntry* tx_entry) const
{
	vector<string> unused;
	if (!tx_entry)
		return unused;

	for (const auto& tx : texturex_)
		if (tx.tx_entry == tx_entry)
		{
			for (const auto& tex : tx.tx_list->textures())
				if (auto name_upper = strutil::upper(tex->name());
					textures_.contains(name_upper) && textures_.at(name_upper).useCount() == 0)
					unused.push_back(tex->name());

			break;
		}

	return unused;
}

// -----------------------------------------------------------------------------
// Returns all unused standalone texture entries
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTextureCleanup::unusedStandaloneTextures() const
{
	vector<ArchiveEntry*> unused;
	for (auto entry : sa_tx_entries_)
		if (string name{ entry->upperNameNoExt() }; textures_.contains(name) && textures_.at(name).useCount() == 0)
			unused.push_back(entry);
	return unused;
}

// -----------------------------------------------------------------------------
// Returns all unused patch entries
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTextureCleanup::unusedPatches() const
{
	vector<ArchiveEntry*> unused;
	for (auto entry : patch_entries_)
		if (string name{ entry->upperNameNoExt() }; patches_.contains(name) && patches_.at(name).useCount() == 0)
			unused.push_back(entry);
	return unused;
}

// -----------------------------------------------------------------------------
// Returns all unused flat entries
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTextureCleanup::unusedFlats() const
{
	vector<ArchiveEntry*> unused;
	for (auto entry : flat_entries_)
		if (string name{ entry->upperNameNoExt() }; flats_.contains(name) && flats_.at(name).useCount() == 0)
			unused.push_back(entry);
	return unused;
}

// -----------------------------------------------------------------------------
// Returns a list of all textures currently in use (name and usage info)
// -----------------------------------------------------------------------------
vector<StringPair> UnusedTextureCleanup::texturesInUse() const
{
	vector<StringPair> result;
	for (const auto& [tex_name, usage_info] : textures_)
		if (usage_info.useCount() > 0)
			result.emplace_back(tex_name, usage_info.usedIn());
	return result;
}

// -----------------------------------------------------------------------------
// Returns a list of all patches currently in use (name and usage info)
// -----------------------------------------------------------------------------
vector<StringPair> UnusedTextureCleanup::patchesInUse() const
{
	vector<StringPair> result;
	for (const auto& [patch_name, usage_info] : patches_)
		if (usage_info.useCount() > 0)
			result.emplace_back(patch_name, usage_info.usedIn());
	return result;
}

// -----------------------------------------------------------------------------
// Returns a list of all flats currently in use (name and usage info)
// -----------------------------------------------------------------------------
vector<StringPair> UnusedTextureCleanup::flatsInUse() const
{
	vector<StringPair> result;
	for (const auto& [flat_name, usage_info] : flats_)
		if (usage_info.useCount() > 0)
			result.emplace_back(flat_name, usage_info.usedIn());
	return result;
}

// -----------------------------------------------------------------------------
// Removes textures [to_remove] from the given TEXTUREx entry [tx_entry]
// -----------------------------------------------------------------------------
bool UnusedTextureCleanup::removeUnusedTextures(ArchiveEntry* tx_entry, const vector<string>& to_remove) const
{
	TextureXList* tx_list = nullptr;
	for (const auto& tx : texturex_)
		if (tx.tx_entry == tx_entry)
		{
			tx_list = tx.tx_list.get();
			break;
		}

	if (!tx_list)
		return false;

	for (const auto& name : to_remove)
		tx_list->removeTexture(tx_list->textureIndex(name));

	if (undo_manager_ && undo_manager_->currentlyRecording())
		undo_manager_->recordUndoStep<EntryDataUS>(tx_entry);

	if (tx_list->format() == TextureXFormat::Textures)
		return tx_list->writeTEXTURESData(tx_entry);
	else
		return tx_list->writeTEXTUREXData(tx_entry, *patch_table_);
}

// -----------------------------------------------------------------------------
// Removes [to_remove] entries from the archive
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::removeUnusedTextureEntries(const vector<ArchiveEntry*>& to_remove)
{
	for (auto entry : to_remove)
		if (entry && archive_)
		{
			archive_->removeEntry(entry);

			// Also remove from cached unused entry lists
			vectorRemoveVal(sa_tx_entries_, entry);
			vectorRemoveVal(patch_entries_, entry);
			vectorRemoveVal(flat_entries_, entry);
		}
}

// -----------------------------------------------------------------------------
// Removes patches from PNAMES that are not used in any TEXTUREx entries.
// Returns a list of removed patch names or an error string
// -----------------------------------------------------------------------------
expected<vector<string>, string> UnusedTextureCleanup::removeUnusedPNAMES()
{
	// Can't do anything withour any PNAMES or TEXTUREx entries
	if (!pnames_ || texturex_.empty())
		return tl::unexpected("No PNAMES or TEXTUREx entries found");

	// Can't modify PNAMES if it's not in the archive
	if (pnames_->parent() != archive_)
		return tl::unexpected("PNAMES entry not in archive");

	// Calculate patch usage for all textures
	patch_table_->clearPatchUsage();
	for (const auto& [tx_entry, tx_list] : texturex_)
	{
		if (tx_entry->typeId() != "texturex")
			continue; // Ignore non-TEXTUREx entries (ie. ZDoom TEXTURES)

		for (const auto& tex : tx_list->textures())
			patch_table_->updatePatchUsage(tex.get());
	}

	// Remove any unused patches
	vector<string> removed;
	for (int i = patch_table_->nPatches() - 1; i >= 0; --i)
		if (patch_table_->patch(i).used_in.empty())
		{
			removed.push_back(patch_table_->patch(i).name);
			patch_table_->removePatch(i);
		}

	// Write PNAMES and re-write TEXTUREx if any patches were removed
	if (!removed.empty())
	{
		if (undo_manager_ && undo_manager_->currentlyRecording())
			undo_manager_->recordUndoStep<EntryDataUS>(pnames_);
		patch_table_->writePNAMES(pnames_);

		// Re-write all TEXTUREx entries
		for (const auto& [tx_entry, tx_list] : texturex_)
			if (tx_entry->typeId() == "texturex")
			{
				if (undo_manager_ && undo_manager_->currentlyRecording())
					undo_manager_->recordUndoStep<EntryDataUS>(tx_entry);
				tx_list->writeTEXTUREXData(tx_entry, *patch_table_);
			}
	}

	return removed;
}

// -----------------------------------------------------------------------------
// Removes patch entries from the archive that correspond to the given
// [patch_names].
// Returns a list of removed entries
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTextureCleanup::removePatchEntries(const vector<string>& patch_names) const
{
	vector<ArchiveEntry*> removed_entries;

	// Remove associated patch entries from the archive if requested
	for (const auto& name : patch_names)
	{
		// Find patch entry in archive
		auto patch_entry = app::resources().getPatchEntry(name, "patches", archive_);
		if (!patch_entry || patch_entry->parent() != archive_)
			patch_entry = app::resources().getPatchEntry(name, "", archive_);

		// Check if we found it (and it's actually in the archive)
		if (!patch_entry || patch_entry->parent() != archive_)
		{
			log::warning("Unable to find patch entry for {}", name);
			continue;
		}

		if (!archive_->removeEntry(patch_entry))
		{
			log::warning("Failed to remove patch entry for {}", name);
			continue;
		}

		removed_entries.push_back(patch_entry);
	}

	return removed_entries;
}

// -----------------------------------------------------------------------------
// Loads all TEXTUREx and ZDoom TEXTURES entries from the archive
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::loadTextureXLists()
{
	pnames_ = nullptr;
	patch_table_.reset();
	texturex_.clear();

	if (!archive_)
		return;

	auto base_resource = app::archiveManager().baseResourceArchive();

	// Find/load PNAMES
	patch_table_ = std::make_unique<PatchTable>();
	pnames_      = archive_->findLast({ .match_type = EntryType::fromId("pnames") });
	if (!pnames_ && base_resource)
		pnames_ = base_resource->findLast({ .match_type = EntryType::fromId("pnames") });
	if (pnames_)
		patch_table_->loadPNAMES(pnames_);

	// Find/load all TEXTUREx lists
	for (auto entry : archive_->findAll({ .match_type = EntryType::fromId("texturex") }))
		if (auto tx_list = std::make_unique<TextureXList>(); tx_list->readTEXTUREXData(entry, *patch_table_))
			texturex_.push_back({ .tx_entry = entry, .tx_list = std::move(tx_list) });

	// Find/load all ZDoom TEXTURES lists
	for (auto entry : archive_->findAll({ .match_type = EntryType::fromId("zdtextures") }))
		if (auto tx_list = std::make_unique<TextureXList>(); tx_list->readTEXTURESData(entry))
			texturex_.push_back({ .tx_entry = entry, .tx_list = std::move(tx_list) });

	// Read all base resource texture names
	if (!base_resource)
		return;
	for (auto entry : base_resource->findAll({ .match_type = EntryType::fromId("texturex") }))
		if (const auto tx_list = std::make_unique<TextureXList>(); tx_list->readTEXTUREXData(entry, *patch_table_))
			for (const auto& tex : tx_list->textures())
				vectorAddUnique(base_resource_textures_, strutil::upper(tex->name()));
}

// -----------------------------------------------------------------------------
// Adds all entries in the given namespace [ns] to the texture usage map [map]
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::addNamespaceEntriesToMap(
	const string&          ns,
	TextureUsageMap&       map,
	vector<ArchiveEntry*>& entries) const
{
	entries = archive_->findAll({ .match_namespace = ns });
	for (auto entry : entries)
	{
		if (entry->typeId() == "marker")
			continue; // Ignore markers

		if (!entry->type()->extraProps().contains("image"))
			continue; // Ignore non-image entries

		map.insert({ string{ entry->upperNameNoExt() }, TextureUsageInfo() });
	}
}

// -----------------------------------------------------------------------------
// Scans all texture usage in the archive
// (maps, ANIMDEFS, ANIMATED, SWITCHES, MAPINFO)
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanTextureUsage()
{
	if (!archive_)
		return;

	bool animated = false;
	bool switches = false;

	ui::setSplashMessage("Scanning texture usage...");
	ui::setSplashProgress(-1.0f);

	vector<ArchiveEntry*> entries;
	archive_->putEntryTreeAsList(entries);
	for (auto entry : entries)
	{
		// Check for map
		bool is_map = false;
		if (entry->isArchive())
		{
			if (entry->parent()->mapDesc(entry).head.lock().get() == entry)
				is_map = true;
		}
		else if (entry->type() == EntryType::mapMarkerType())
			is_map = true;
		if (is_map)
			scanMap(entry->parent()->mapDesc(entry));

		// ANIMDEFS
		if (entry->typeId() == "animdefs")
			scanAnimdefs(*entry);

		// ANIMATED
		if (entry->typeId() == "animated")
		{
			scanAnimated(*entry);
			animated = true;
		}

		// SWITCHES
		if (entry->typeId() == "switches")
		{
			scanSwitches(*entry);
			switches = true;
		}

		// *MAPINFO
		static vector<string> mapinfo_types = { "mapinfo", "zmapinfo", "emapinfo", "umapinfo" };
		for (const auto& type : mapinfo_types)
		{
			if (entry->typeId() == type)
			{
				scanMapInfo(*entry);
				break;
			}
		}
	}

	// Scan default animations if no ANIMATED entries were found
	if (!animated)
		if (auto default_anim = app::programResource()->entryAtPath("animated.lmp"))
			scanAnimated(*default_anim, true);

	// Scan default switches if no SWITCHES entries were found
	if (!switches)
		if (auto default_switches = app::programResource()->entryAtPath("switches.lmp"))
			scanSwitches(*default_switches, true);
}

// -----------------------------------------------------------------------------
// Scans patch usage from the patch table and TEXTUREx lists
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanPatchUsage()
{
	// Add patch usage from the patch table and TEXTUREx lists
	for (const auto& patch : patch_table_->patches())
		addTextureUsage(patches_, TextureUsageInfo::UsageType::PatchTable, patch.name, pnames_->name(), false);
	for (const auto& [tx_entry, tx_list] : texturex_)
	{
		if (!tx_entry)
			continue;
		for (const auto& tex : tx_list->textures())
			for (const auto& patch : tex->patches())
				addTextureUsage(patches_, TextureUsageInfo::UsageType::CTexture, patch->name(), tx_entry->name(), true);
	}
}

// -----------------------------------------------------------------------------
// Adds a usage [source] for [texture] to the given [usage_map]
// (only if the texture already exists in the map)
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::addTextureUsage(
	TextureUsageMap&            usage_map,
	TextureUsageInfo::UsageType type,
	const string&               texture,
	const string&               source,
	bool                        inc_count)
{
	if (auto tex_upper = strutil::upper(texture); usage_map.contains(tex_upper))
		usage_map.at(tex_upper).addUsage(type, source, inc_count);
}

// -----------------------------------------------------------------------------
// Scans the given [map] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanMap(const MapDesc& map)
{
	MapDesc scan_map = map;

	// Check for map archive
	Archive tempwad(ArchiveFormat::Wad);
	auto    m_head = map.head.lock();
	if (map.archive && m_head)
	{
		tempwad.open(m_head->data());
		auto amaps = tempwad.detectMaps();
		if (!amaps.empty())
			scan_map = amaps[0];
		else
			return;
	}

	ui::setSplashProgressMessage(fmt::format("Scanning {}", scan_map.name));
	switch (scan_map.format)
	{
	case MapFormat::UDMF: scanMapUDMF(scan_map); break;
	case MapFormat::Doom: scanMapDoom(scan_map); break;
	default:              break; // Unsupported map format
	}
}

// -----------------------------------------------------------------------------
// Scans the given Doom format [map] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanMapDoom(const MapDesc& map)
{
	auto head = map.head.lock();
	if (!head)
		return;

	auto entry = head->nextEntry();
	while (entry)
	{
		if (entry->typeId() == "map_sidedefs")
			scanSidedefs(*entry, map.name);
		else if (entry->typeId() == "map_sectors")
			scanSectors(*entry, map.name);

		if (entry == map.end.lock().get())
			break;

		entry = entry->nextEntry();
	}
}

// -----------------------------------------------------------------------------
// Scans the given UDMF format [map] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanMapUDMF(const MapDesc& map)
{
	ArchiveEntry* textmap = nullptr;
	if (auto head = map.head.lock(); head && head->nextEntry())
		textmap = head->nextEntry();

	if (!textmap)
		return;

	Tokenizer tz;
	tz.setSpecialCharacters("{};=");
	tz.openMem(textmap->data(), "TEXTMAP");

	// Go through text tokens
	while (!tz.atEnd())
	{
		// Check for sidedef definition
		if (tz.check("sidedef"))
		{
			tz += 2; // Skip sidedef {

			while (!tz.check('}') && !tz.atEnd())
			{
				// Check for texture property
				if (tz.check("texturetop") || tz.check("texturemiddle") || tz.check("texturebottom"))
				{
					tz += 2; // Skip <texture> =

					// Add texture usage
					addMapTextureUsage(tz.current().text, map.name, true, false);
				}

				++tz;
			}
		}
		// Check for sector definition
		else if (tz.check("sector"))
		{
			tz += 2; // Skip sector {

			while (!tz.check('}') && !tz.atEnd())
			{
				// Check for texture property
				if (tz.check("texturefloor") || tz.check("textureceiling"))
				{
					tz += 2; // Skip <texture> =

					// Add texture usage
					addMapTextureUsage(tz.current().text, map.name, false, true);
				}

				++tz;
			}
		}

		// Next token
		++tz;

		ui::setSplashProgress(-1.0f);
	}
}

// -----------------------------------------------------------------------------
// Scans the given Doom SIDEDEFS [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanSidedefs(const ArchiveEntry& entry, const string& map_name)
{
	DoomMapFormat::SideDef sdef;

	int nsides = entry.size() / 30;
	entry.seek(0, SEEK_SET);
	for (int s = 0; s < nsides; s++)
	{
		// Read side data
		entry.read(&sdef, 30);

		// Get textures
		auto tex_lower  = strutil::viewFromChars(sdef.tex_lower, 8);
		auto tex_middle = strutil::viewFromChars(sdef.tex_middle, 8);
		auto tex_upper  = strutil::viewFromChars(sdef.tex_upper, 8);

		// Add texture usage
		if (!tex_lower.empty() && tex_lower != "-")
			addMapTextureUsage(string{ tex_lower }, map_name, true, false);
		if (!tex_middle.empty() && tex_middle != "-")
			addMapTextureUsage(string{ tex_middle }, map_name, true, false);
		if (!tex_upper.empty() && tex_upper != "-")
			addMapTextureUsage(string{ tex_upper }, map_name, true, false);

		ui::setSplashProgress(-1.0f);
	}
}

// -----------------------------------------------------------------------------
// Scans the given Doom SECTORS [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanSectors(const ArchiveEntry& entry, const string& map_name)
{
	DoomMapFormat::Sector sec;

	int nsec = entry.size() / 26;
	entry.seek(0, SEEK_SET);
	for (int s = 0; s < nsec; s++)
	{
		// Read sector data
		entry.read(&sec, 26);

		// Get textures
		auto tex_floor = strutil::viewFromChars(sec.f_tex, 8);
		auto tex_ceil  = strutil::viewFromChars(sec.c_tex, 8);

		// Add to texture usage map
		if (!tex_floor.empty())
			addMapTextureUsage(string{ tex_floor }, map_name, false, true);
		if (!tex_ceil.empty())
			addMapTextureUsage(string{ tex_ceil }, map_name, false, true);

		ui::setSplashProgress(-1.0f);
	}
}

// -----------------------------------------------------------------------------
// Adds [map_name] as a usage for the given texture [tex_name] if it exists in
// the [tex]ture and/or [flat] maps
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::addMapTextureUsage(const string& tex_name, const string& map_name, bool tex, bool flat)
{
	auto tex_upper = strutil::upper(tex_name);
	if ((tex || options_.map_mix_tex_flats) && textures_.contains(tex_upper))
		textures_.at(tex_upper).addUsage(TextureUsageInfo::UsageType::Map, map_name);
	if ((flat || options_.map_mix_tex_flats) && flats_.contains(tex_upper))
		flats_.at(tex_upper).addUsage(TextureUsageInfo::UsageType::Map, map_name);
}

// -----------------------------------------------------------------------------
// Scans the given ANIMDEFS [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanAnimdefs(const ArchiveEntry& entry)
{
	ui::setSplashProgressMessage(fmt::format("Scanning {}", entry.name()));

	game::Animdefs defs;
	if (!defs.readAnimdefs(entry))
		return;

	scanParsedAnimationDefs(defs, entry.name());
}

// -----------------------------------------------------------------------------
// Scans the given ANIMATED [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanAnimated(const ArchiveEntry& entry, bool is_default)
{
	ui::setSplashProgressMessage(fmt::format("Scanning {}", entry.name()));

	game::Animdefs defs;
	if (!defs.readAnimated(entry))
		return;

	scanParsedAnimationDefs(defs, is_default ? "Default Animations" : entry.name());
}

// -----------------------------------------------------------------------------
// Scans the given SWITCHES [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanSwitches(const ArchiveEntry& entry, bool is_default)
{
	ui::setSplashProgressMessage(fmt::format("Scanning {}", entry.name()));

	game::Animdefs defs;
	if (!defs.readSwitches(entry))
		return;

	scanParsedAnimationDefs(defs, is_default ? "Default Switches" : entry.name());
}

// -----------------------------------------------------------------------------
// Scans parsed animation definitions [animdefs] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanParsedAnimationDefs(const game::Animdefs& animdefs, const string& entry_name)
{
	// Animations
	for (const auto& anim : animdefs.animations())
	{
		auto& map = anim.type == game::Animdefs::AnimType::Flat ? flats_ : textures_;
		addTextureUsage(map, TextureUsageInfo::UsageType::Animation, anim.texture, entry_name, false);
		for (const auto& frame : anim.frames)
			if (frame.name != anim.texture)
				addTextureUsage(map, TextureUsageInfo::UsageType::Animation, frame.name, entry_name, false);
	}

	// Switches
	for (const auto& sw : animdefs.switches())
	{
		addTextureUsage(textures_, TextureUsageInfo::UsageType::Animation, sw.texture, entry_name, false);
		for (const auto& frame : sw.on)
			if (frame.name != sw.texture)
				addTextureUsage(textures_, TextureUsageInfo::UsageType::Animation, frame.name, entry_name, false);
		for (const auto& frame : sw.off)
			if (frame.name != sw.texture)
				addTextureUsage(textures_, TextureUsageInfo::UsageType::Animation, frame.name, entry_name, false);
	}

	// Animated doors
	for (const auto& door : animdefs.animatedDoors())
	{
		addTextureUsage(textures_, TextureUsageInfo::UsageType::Animation, door.texture, entry_name, false);
		for (const auto& frame : door.frames)
			if (frame != door.texture)
				addTextureUsage(textures_, TextureUsageInfo::UsageType::Animation, frame, entry_name, false);
	}
}

// -----------------------------------------------------------------------------
// Scans the given MAPINFO [entry] for texture usage
// -----------------------------------------------------------------------------
void UnusedTextureCleanup::scanMapInfo(const ArchiveEntry& entry)
{
	ui::setSplashProgressMessage(fmt::format("Scanning {}", entry.name()));

	using MapInfoFormat = game::MapInfo::Format;

	// Detect MapInfo format
	MapInfoFormat format;
	if (entry.typeId() == "zmapinfo" || entry.typeId() == "mapinfo_ns")
		format = MapInfoFormat::ZDoomNew;
	else if (entry.typeId() == "emapinfo")
		format = MapInfoFormat::Eternity;
	else if (entry.typeId() == "umapinfo")
		format = MapInfoFormat::Universal;
	else
		format = game::MapInfo::detectMapInfoType(&entry);

	// ZMAPINFO
	if (format == MapInfoFormat::ZDoomNew)
	{
		game::MapInfo mapinfo;
		if (mapinfo.parseZMapInfo(&entry))
		{
			// Check sky textures in all maps
			for (const auto& map : mapinfo.maps())
			{
				if (!map.sky1.empty())
					addTextureUsage(textures_, TextureUsageInfo::UsageType::SkyTexture, map.sky1, entry.name(), false);
				if (!map.sky2.empty())
					addTextureUsage(textures_, TextureUsageInfo::UsageType::SkyTexture, map.sky2, entry.name(), false);
			}
		}
	}

	// EMAPINFO
	else if (format == MapInfoFormat::Eternity)
	{
		// TODO: Full EMAPINFO parsing in game::MapInfo.
		//       For now, just look for "skyname = <texture>" manually

		Tokenizer tz;
		tz.openMem(entry.data(), entry.name());

		while (!tz.atEnd())
		{
			// Check for "skyname = <texture>"
			if (tz.checkCI("skyname") && tz.checkNext('='))
			{
				tz += 2;
				addTextureUsage(
					textures_, TextureUsageInfo::UsageType::SkyTexture, tz.current().text, entry.name(), false);
			}

			++tz;
		}
	}

	// UMAPINFO
	else if (format == MapInfoFormat::Universal)
	{
		// TODO: Full UMAPINFO parsing in game::MapInfo.
		//       For now, just look for "skytexture = <texture>" manually

		Tokenizer tz;
		tz.openMem(entry.data(), entry.name());

		while (!tz.atEnd())
		{
			// Check for "skytexture = <texture>"
			if (tz.checkCI("skytexture") && tz.checkNext('='))
			{
				tz += 2;
				addTextureUsage(
					textures_, TextureUsageInfo::UsageType::SkyTexture, tz.current().text, entry.name(), false);
			}

			++tz;
		}
	}

	// MAPINFO (Hexen / Old ZDoom)
	else
	{
		// TODO: Full MAPINFO parsing in game::MapInfo.
		//       For now, just look for "sky1 <texture>" and "sky2 <texture>"
		//       manually (we may get some false-positives but it'll do for now)

		Tokenizer tz;
		tz.openMem(entry.data(), entry.name());

		while (!tz.atEnd())
		{
			// Check for "sky1 <texture>"
			if (tz.checkCI("sky1"))
			{
				++tz;
				addTextureUsage(
					textures_, TextureUsageInfo::UsageType::SkyTexture, tz.current().text, entry.name(), false);
			}

			// Check for "sky2 <texture>"
			else if (tz.checkCI("sky2"))
			{
				++tz;
				addTextureUsage(
					textures_, TextureUsageInfo::UsageType::SkyTexture, tz.current().text, entry.name(), false);
			}

			++tz;
		}
	}
}
