
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    Animdefs.cpp
// Description: Class to handle reading and writing of *ZDoom ANIMDEFS, as well
//              as Boom ANIMATED/SWITCHES data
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
#include "Animdefs.h"
#include "App.h"
#include "Archive/Archive.h"
#include "Archive/ArchiveEntry.h"
#include "Archive/ArchiveManager.h"
#include "Archive/EntryType/EntryType.h"
#include "General/ResourceManager.h"
#include "Graphics/CTexture/PatchTable.h"
#include "Graphics/CTexture/TextureXList.h"
#include "MainEditor/BinaryControlLump.h"
#include "MainEditor/MainEditor.h"
#include "Utility/ParseIssue.h"
#include "Utility/StringUtils.h"
#include "Utility/Tokenizer.h"

using namespace slade;
using namespace game;


// -----------------------------------------------------------------------------
//
// Structs
//
// -----------------------------------------------------------------------------
namespace
{
// A struct to represent the source of an animation frame, either an entry or a
// TEXTUREx texture
struct FrameSource
{
	ArchiveEntry* entry    = nullptr;
	TextureXList* tx_list  = nullptr;
	int           tx_index = -1;

	bool valid() const { return entry || (tx_list && tx_index >= 0); }

	string name() const
	{
		if (entry)
			return string{ entry->nameNoExt() };

		if (tx_list && tx_index >= 0 && tx_index < tx_list->size())
			return tx_list->texture(tx_index)->name();

		return "";
	}
};
} // namespace


// -----------------------------------------------------------------------------
//
// Functions
//
// -----------------------------------------------------------------------------
namespace
{
// -----------------------------------------------------------------------------
// Finds an entry with the given [name] in the given [archive] or any open
// resource archive
// -----------------------------------------------------------------------------
FrameSource findFrameSource(
	const string&                                      name,
	const Archive*                                     archive,
	std::map<ArchiveEntry*, unique_ptr<TextureXList>>& texturex,
	bool                                               texture = true,
	bool                                               both    = true)
{
	FrameSource source;

	// Try resource manager for standalone textures/flats first
	if (texture)
	{
		if (auto entry = app::resources().getTextureEntry(name, "textures", archive))
			source.entry = entry;
		else if (auto entry = app::resources().getTextureEntry(name, "", archive))
			source.entry = entry;
	}
	else if (auto entry = app::resources().getFlatEntry(name, archive))
		source.entry = entry;

	if (source.entry)
		return source;

	// Try TEXTUREx
	ArchiveEntry* tx_list_entry = nullptr;
	if (auto tex = app::resources().getTexture(name, {}, archive, nullptr, &tx_list_entry))
		if (auto tx_list = texturex[tx_list_entry].get())
			return { .tx_list = tx_list, .tx_index = tx_list->textureIndex(tex->name()) };

	// Try the opposite type if [both] is true
	if (both)
		return findFrameSource(name, archive, texturex, !texture, false);

	return source;
}

// -----------------------------------------------------------------------------
// Returns the entry at [index] after [base] in the archive (where [base] is
// index 1), or nullptr if it doesn't exist
// -----------------------------------------------------------------------------
FrameSource animationFrame(const FrameSource& base, int index)
{
	if (!base.valid() || index < 1)
		return {};

	if (base.entry)
	{
		auto entry = base.entry;
		for (int i = 1; i < index; ++i)
		{
			if (entry->nextEntry())
				entry = entry->nextEntry();
			else
				return {};
		}
		return { .entry = entry };
	}
	else
	{
		if (!base.tx_list || base.tx_index < 0)
			return {};

		int next_index = base.tx_index + index - 1;
		if (next_index >= base.tx_list->size())
			return {};

		return { .tx_list = base.tx_list, .tx_index = next_index };
	}
}

// -----------------------------------------------------------------------------
// Returns a vector of the names of all entries from [base] to [last] in
// the archive
// -----------------------------------------------------------------------------
vector<string> animationRangeNames(const FrameSource& base, const FrameSource& last)
{
	vector<string> names;

	if (!base.valid())
		return names;

	if (base.entry)
	{
		auto entry = base.entry;
		while (entry)
		{
			names.emplace_back(entry->nameNoExt());

			if (entry == last.entry)
				break;

			entry = entry->nextEntry();
		}
	}
	else if (base.tx_list)
	{
		for (int i = base.tx_index; i < base.tx_list->size(); ++i)
		{
			names.emplace_back(base.tx_list->texture(i)->name());

			if (base.tx_list->texture(i)->name() == last.tx_list->texture(last.tx_index)->name())
				break;
		}
	}

	return names;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS SWITCH sequence (on/off) from [tz] into [sw]
// -----------------------------------------------------------------------------
bool parseSwitchSequence(Tokenizer& tz, Animdefs::Switch& sw)
{
	bool on = tz.checkCI("on");
	++tz;

	while (!tz.atEnd())
	{
		if (tz.checkCI("pic"))
		{
			++tz;

			Animdefs::Frame frame;

			// Name
			frame.name = tz.current().text;
			++tz;

			// Tics <duration>
			if (tz.checkCI("tics"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_min = tz.current().asFloat();
			}

			// Rand <min> <max>
			else if (tz.checkCI("rand"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_min = tz.current().asFloat();
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_max = tz.current().asFloat();
			}

			if (on)
				sw.on.push_back(frame);
			else
				sw.off.push_back(frame);

			++tz;
		}

		else if (tz.checkCI("sound"))
		{
			++tz;
			if (on && sw.on_sound.empty())
				sw.on_sound = tz.current().text;
			else if (!on && sw.off_sound.empty())
				sw.off_sound = tz.current().text;
			++tz;
		}

		else
			break;
	}

	return true;
}

// -----------------------------------------------------------------------------
// Returns a string representing the given [frame] in ANIMDEFS format
// -----------------------------------------------------------------------------
string framePicDefinition(const Animdefs::Frame& frame)
{
	if (frame.tics_max > 0)
		return fmt::format("pic {} rand {} {}", frame.asString(), frame.tics_min, frame.tics_max);
	else
		return fmt::format("pic {} tics {}", frame.asString(), frame.tics_min);
}
} // namespace


// -----------------------------------------------------------------------------
//
// Animdefs Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Animdefs class constructor
// -----------------------------------------------------------------------------
Animdefs::Animdefs() = default;

// -----------------------------------------------------------------------------
// Animdefs class destructor
// -----------------------------------------------------------------------------
Animdefs::~Animdefs() = default;

// -----------------------------------------------------------------------------
// Reads *ZDoom ANIMDEFS data from [entry]
// -----------------------------------------------------------------------------
bool Animdefs::readAnimdefs(const ArchiveEntry& entry, ParseIssueLog* issues)
{
	Tokenizer tz;
	tz.setSpecialCharacters("");
	if (!tz.openMem(entry.data(), entry.name()))
		return false;

	if (issues)
	{
		issues->open(&tz);
		issue_log_ = issues;
	}

	loadTextureXLists();

	while (!tz.atEnd())
	{
		// Animation
		if (tz.checkCI("texture") || tz.checkCI("flat"))
			parseAnimation(tz, entry.parent());

		// Switch
		else if (tz.checkCI("switch"))
			parseSwitch(tz);

		// Warp
		else if (tz.checkCI("warp") || tz.checkCI("warp2"))
			parseWarp(tz);

		// Animated door
		else if (tz.checkCI("animateddoor"))
			parseAnimatedDoor(tz, entry.parent());

		// Camera or canvas texture
		else if (tz.checkCI("cameratexture") || tz.checkCI("canvastexture"))
			parseCameraOrCanvasTexture(tz);

		// Fire texture
		else if (tz.checkCI("firetexture"))
			parseFireTexture(tz);

		else
			++tz;
	}

	if (issue_log_)
		issue_log_->close();

	return true;
}

// -----------------------------------------------------------------------------
// Reads Boom ANIMATED data from [entry]
// -----------------------------------------------------------------------------
bool Animdefs::readAnimated(const ArchiveEntry& entry)
{
	auto   cursor = entry.rawData();
	auto   eodata = cursor + entry.size();
	string conversion;

	loadTextureXLists();

	while (cursor < eodata && *cursor != animtype::STOP)
	{
		// Read ANIMATED entry
		if (cursor + sizeof(AnimatedEntry) > eodata)
		{
			log::error(1, "ANIMATED entry is corrupt");
			return false;
		}
		auto anim_entry = reinterpret_cast<const AnimatedEntry*>(cursor);

		// Create animation definition
		Animation animation;
		animation.texture = anim_entry->first;
		animation.type  = (anim_entry->type & animtype::MASK) == animtype::TEXTURE ? AnimType::Texture : AnimType::Flat;
		animation.range = true;
		if (anim_entry->type & animtype::DECALS)
			animation.allow_decals = true;

		// Add frames to animation
		auto speed       = static_cast<double>(anim_entry->speed);
		auto first_frame = findFrameSource(
			anim_entry->first, entry.parent(), texturex_, animation.type == AnimType::Texture);
		auto last_frame = findFrameSource(
			anim_entry->last, entry.parent(), texturex_, animation.type == AnimType::Texture);
		if (!first_frame.valid() || !last_frame.valid())
		{
			// Unable to find first and/or last frame source(s),
			// just add the start and end names as-is
			if (!first_frame.valid())
				log::warning("Unable to find first texture for animation {}", anim_entry->first);
			else if (!last_frame.valid())
				log::warning("Unable to find last texture {} for animation {}", anim_entry->last, anim_entry->first);
			animation.frames.push_back({ .name = anim_entry->first, .tics_min = speed, .tics_max = -1 });
			animation.frames.push_back({ .name = anim_entry->last, .tics_min = speed, .tics_max = -1 });
		}
		else
		{
			for (const auto& name : animationRangeNames(first_frame, last_frame))
				animation.frames.push_back({ .name = name, .tics_min = speed, .tics_max = -1 });
		}

		animations_.push_back(animation);

		cursor += sizeof(AnimatedEntry);
	}

	return true;
}

// -----------------------------------------------------------------------------
// Reads Boom SWITCHES data from [entry]
// -----------------------------------------------------------------------------
bool Animdefs::readSwitches(const ArchiveEntry& entry)
{
	auto   cursor = entry.rawData();
	auto   eodata = cursor + entry.size();
	string conversion;

	while (cursor < eodata && *cursor != switchtype::STOP)
	{
		// Read SWITCHES entry
		if (cursor + sizeof(SwitchesEntry) > eodata)
		{
			log::error(1, "SWITCHES entry is corrupt");
			return false;
		}
		auto sw_entry = reinterpret_cast<const SwitchesEntry*>(cursor);

		// Create switch definition
		Switch sw;
		sw.texture = sw_entry->off;
		switch (sw_entry->type)
		{
		case switchtype::DEMO: sw.game = SwitchGame::DoomShareware; break;
		case switchtype::FULL: sw.game = SwitchGame::DoomRegistered; break;
		case switchtype::COMM: sw.game = SwitchGame::Doom2; break;
		default:
			log::warning("Unknown game ({}) for switch {}, defaulting to 'any'", sw_entry->type, sw_entry->off);
			sw.game = SwitchGame::Any;
			break;
		}
		sw.on.push_back({ .name = sw_entry->on, .tics_min = 0, .tics_max = -1 });
		sw.off.push_back({ .name = sw_entry->off, .tics_min = 0, .tics_max = -1 });

		switches_.push_back(sw);

		cursor += sizeof(SwitchesEntry);
	}

	return true;
}

// -----------------------------------------------------------------------------
// Reads Boom SWANTBLS data from [entry]
// -----------------------------------------------------------------------------
bool Animdefs::readSwantbls(const ArchiveEntry& entry)
{
	Tokenizer tz;
	tz.setSpecialCharacters("");
	tz.setCommentTypes(Tokenizer::CommentTypes::Hash);
	tz.openMem(entry.data(), entry.name());

	loadTextureXLists();

	while (!tz.atEnd())
	{
		// Animated flats or textures
		if (tz.check("[TEXTURES]") || tz.check("[FLATS]"))
		{
			Animation anim;
			anim.type = tz.check("[TEXTURES]") ? AnimType::Texture : AnimType::Flat;

			++tz;
			vector<Tokenizer::Token> tokens;
			while (!tz.atEnd())
			{
				// The first token of a row is a number, if not we're starting
				// a different section
				if (!tz.current().isInteger())
					break;

				// Get tokens for this row (spd, last, first)
				tokens = tz.getTokens(3);
				if (tokens.size() < 3)
					break;

				// Get speed and first/last frames
				auto speed       = static_cast<double>(tokens[0].asInt());
				auto first_frame = findFrameSource(
					tokens[2].text, entry.parent(), texturex_, anim.type == AnimType::Texture);
				auto last_frame = findFrameSource(
					tokens[1].text, entry.parent(), texturex_, anim.type == AnimType::Texture);

				// Add frames to animation
				anim.texture = tokens[2].text;
				anim.frames.clear();
				if (!first_frame.valid() || !last_frame.valid())
				{
					// Unable to find first and/or last frame source(s),
					// just add the start and end names as-is
					if (!first_frame.valid())
						log::warning("Unable to find first texture for animation {}", tokens[2].text);
					else if (!last_frame.valid())
						log::warning("Unable to find last texture {} for animation {}", tokens[1].text, tokens[2].text);
					anim.frames.push_back({ .name = tokens[2].text, .tics_min = speed, .tics_max = -1 });
					anim.frames.push_back({ .name = tokens[1].text, .tics_min = speed, .tics_max = -1 });
				}
				else
				{
					for (const auto& name : animationRangeNames(first_frame, last_frame))
						anim.frames.push_back({ .name = name, .tics_min = speed, .tics_max = -1 });
				}

				animations_.push_back(anim);
			}
		}

		// Switches
		else if (tz.check("[SWITCHES]"))
		{
			Switch sw;
			sw.on.resize(1);
			sw.off.resize(1);

			++tz;
			vector<Tokenizer::Token> tokens;
			while (!tz.atEnd())
			{
				// The first token of a row is a number, if not we're starting
				// a different section
				if (!tz.current().isInteger())
					break;

				// Get tokens for this row (epi (game), texture1 (off), texture2 (on))
				tokens = tz.getTokens(3);
				if (tokens.size() < 3)
					break;

				// Set game (must be doom)
				switch (tokens[0].asInt())
				{
				case 1: sw.game = SwitchGame::DoomShareware; break;
				case 2: sw.game = SwitchGame::DoomRegistered; break;
				case 3: sw.game = SwitchGame::Doom2; break;
				default:
					log::warning(
						"Invalid 'episode' value {} for switch {}, defaulting to doom 2",
						tokens[0].asInt(),
						tokens[1].text);
					sw.game = SwitchGame::Doom2;
					++tz;
					continue;
				}

				// Set frames and add switch
				sw.texture     = tokens[1].text;
				sw.off[0].name = tokens[1].text;
				sw.on[0].name  = tokens[2].text;
				switches_.push_back(sw);
			}
		}

		else
			++tz;
	}

	return true;
}

// -----------------------------------------------------------------------------
// Writes all animation definitions to [entry] in ANIMDEFS format
// -----------------------------------------------------------------------------
void Animdefs::writeAnimdefs(ArchiveEntry& entry) const
{
	string output = "// ANIMDEFS lump generated by SLADE3\n// on " + wxNow().utf8_string() + "\n\n";

	// Animated textures/flats
	vector<string> parts;
	if (!animations_.empty())
		writeAnimations(output);

	// Switches
	if (!switches_.empty())
		writeSwitches(output);

	// TODO: Warps, animated doors, camera/canvas textures, fire textures, notrim
	//       (we don't really need these yet, but they should be implemented eventually)

	entry.importMem(output.data(), output.size());
}

// -----------------------------------------------------------------------------
// Writes animation definitions to [entry] in Boom ANIMATED format
// -----------------------------------------------------------------------------
void Animdefs::writeAnimated(ArchiveEntry& entry) const
{
	vector<u8> data;
	for (const auto& anim : animations_)
	{
		if (anim.frames.empty())
		{
			log::warning("Animation {} has no frames, ignoring", anim.texture);
			continue;
		}

		const auto& first = anim.frames.front();
		const auto& last  = anim.frames.back();
		if (first.name.empty() || first.name.size() > 8 || last.name.empty() || last.name.size() > 8)
		{
			log::warning("Animation {} has invalid frame name (must be 1 to 8 characters), ignoring", anim.texture);
			continue;
		}
		if (first.tics_min < 0)
		{
			log::warning("Animation {} has invalid duration {}, ignoring", anim.texture, first.tics_min);
			continue;
		}

		AnimatedEntry ae = {};
		ae.type          = anim.type == AnimType::Texture ? animtype::TEXTURE : animtype::FLAT;
		if (anim.allow_decals)
			ae.type |= animtype::DECALS;
		strutil::writeChars(first.name, ae.first, 8);
		strutil::writeChars(last.name, ae.last, 8);
		ae.speed = static_cast<u32>(first.tics_min);

		auto edata = reinterpret_cast<const u8*>(&ae);
		data.insert(data.end(), edata, edata + sizeof(ae));
	}

	data.push_back(animtype::STOP);

	if (!entry.importMem(data.data(), data.size()))
		log::error("Unable to write ANIMATED data to {}", entry.name());
}

// -----------------------------------------------------------------------------
// Writes switch definitions to [entry] in Boom SWITCHES format
// -----------------------------------------------------------------------------
void Animdefs::writeSwitches(ArchiveEntry& entry) const
{
	vector<uint8_t> data;
	for (const auto& sw : switches_)
	{
		if (sw.on.empty())
		{
			log::warning("Switch {} has no on frame, ignoring", sw.texture);
			continue;
		}

		const auto& on = sw.on.back().name;
		if (sw.texture.empty()
			|| sw.texture.size() > 8
			|| sw.texture.find('\0') != string::npos
			|| on.empty()
			|| on.size() > 8
			|| on.find('\0') != string::npos)
		{
			log::warning("Switch {} has invalid texture name (must be 1 to 8 characters), ignoring", sw.texture);
			continue;
		}

		// Determine 'episode' value
		u16 type;
		switch (sw.game)
		{
		case SwitchGame::DoomShareware:  type = 1; break;
		case SwitchGame::DoomRegistered: type = 2; break;
		case SwitchGame::Doom2:          type = 3; break;
		case SwitchGame::Any:
			log::warning("Switch {} applies to any game, defaulting to doom2", sw.texture);
			type = 3;
			break;
		default: log::error("Switch {} game is not supported in SWITCHES, ignoring", sw.texture); continue;
		}

		SwitchesEntry se = {};
		strutil::writeChars(sw.texture, se.off, 9);
		strutil::writeChars(on, se.on, 9);
		se.type = type;

		auto se_data = reinterpret_cast<const uint8_t*>(&se);
		data.insert(data.end(), se_data, se_data + sizeof(se));
	}

	data.insert(data.end(), 20, 0);

	if (!entry.importMem(data.data(), data.size()))
		log::error("Unable to write SWITCHES data to {}", entry.name());
}

// -----------------------------------------------------------------------------
// Writes all animations and switches to [entry] in SWANTBLS format
// -----------------------------------------------------------------------------
void Animdefs::writeSwantbls(ArchiveEntry& entry) const
{
	string output = "# SWANTBLS data generated by SLADE 3\n# on " + wxNow().utf8_string() + "\n#\n"
				"# This file is input for SWANTBLS.EXE, it specifies the switchnames\n"
				"# and animated textures and flats usable with BOOM. The output of\n"
				"# SWANTBLS is two lumps, SWITCHES.LMP and ANIMATED.LMP that should\n"
				"# be inserted in the PWAD as lumps.\n#\n";

	// Animations
	if (!animations_.empty())
	{
		// Textures
		output += "#animated textures, spd is number of frames between changes\n[TEXTURES]\n";
		output += "#spd    last        first\n";
		for (const auto& anim : animations_)
		{
			if (anim.frames.empty() || anim.type != AnimType::Texture)
				continue;

			output += fmt::format(
				"{:<8d}{:<12}{:<12}\n",
				static_cast<int>(anim.frames[0].tics_min),
				anim.frames.back().name,
				anim.frames[0].name);
		}

		// Flats
		output += "\n#animated flats, spd is number of frames between changes\n[FLATS]\n";
		output += "#spd    last        first\n";
		for (const auto& anim : animations_)
		{
			if (anim.frames.empty() || anim.type != AnimType::Flat)
				continue;

			output += fmt::format(
				"{:<8d}{:<12}{:<12}\n",
				static_cast<int>(anim.frames[0].tics_min),
				anim.frames.back().name,
				anim.frames[0].name);
		}
	}

	// Switches
	if (!switches_.empty())
	{
		output += "\n#switches usable with each IWAD, 1=SW, 2=registered DOOM, 3=DOOM2\n[SWITCHES]\n";
		output += "#epi    texture1    texture2\n";
		for (const auto& sw : switches_)
			output += fmt::format(
				"{:<8}{:<12}{:<12}\n", static_cast<int>(sw.game), sw.off.front().name, sw.on.front().name);
	}

	entry.importMem(output.data(), output.size());
}

// -----------------------------------------------------------------------------
// Returns true if [name] is used in any animation or switch, false otherwise
// -----------------------------------------------------------------------------
bool Animdefs::textureInUse(string_view name) const
{
	// Check animations
	for (const auto& anim : animations_)
	{
		if (strutil::equalCI(anim.texture, name))
			return true;
		for (const auto& frame : anim.frames)
			if (strutil::equalCI(frame.name, name))
				return true;
	}

	// Check switches
	for (const auto& sw : switches_)
	{
		if (strutil::equalCI(sw.texture, name))
			return true;
		for (const auto& frame : sw.on)
			if (strutil::equalCI(frame.name, name))
				return true;
		for (const auto& frame : sw.off)
			if (strutil::equalCI(frame.name, name))
				return true;
	}

	// Check animated doors
	for (const auto& door : animated_doors_)
	{
		if (strutil::equalCI(door.texture, name))
			return true;
		for (const auto& frame : door.frames)
			if (strutil::equalCI(frame, name))
				return true;
	}

	return false;
}

// -----------------------------------------------------------------------------
// Loads all TEXTUREx and TEXTURES entries from open resource archives, for use
// in finding index-based animation frame names
// -----------------------------------------------------------------------------
void Animdefs::loadTextureXLists()
{
	if (texturex_loaded_)
		return;

	// TEXTUREx
	PatchTable ptable;
	auto       tx = app::archiveManager().findAllResourceEntries({ .match_type = EntryType::fromId("texturex") });
	for (auto* entry : tx)
	{
		texturex_[entry] = std::make_unique<TextureXList>();
		texturex_[entry]->readTEXTUREXData(entry, ptable);
	}

	// TEXTURES
	tx = app::archiveManager().findAllResourceEntries({ .match_type = EntryType::fromId("zdtextures") });
	for (auto* entry : tx)
	{
		texturex_[entry] = std::make_unique<TextureXList>();
		texturex_[entry]->readTEXTURESData(entry);
	}

	texturex_loaded_ = true;
}

// -----------------------------------------------------------------------------
// Logs a warning [message] to the currently active parse issue log (if any)
// -----------------------------------------------------------------------------
void Animdefs::logWarning(string_view message) const
{
	if (issue_log_)
		issue_log_->warn(message);
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS animation (TEXTURE/FLAT) definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseAnimation(Tokenizer& tz, const Archive* archive)
{
	Animation anim;

	// Type
	if (tz.checkCI("texture"))
		anim.type = AnimType::Texture;
	else if (tz.checkCI("flat"))
		anim.type = AnimType::Flat;
	else
		return false;
	++tz;

	// Optional flag
	if (tz.checkCI("optional"))
	{
		anim.optional = true;
		++tz;
	}

	// Animation name
	anim.texture    = tz.current().text;
	auto base_frame = findFrameSource(anim.texture, archive, texturex_, anim.type == AnimType::Texture);
	if (!base_frame.valid())
		logWarning(
			fmt::format(
				"Unable to find base texture for animation {}, RANGE or index-based PIC definitions will not be parsed",
				anim.texture));
	++tz;

	// NoTrim definition (not an animation)
	if (!anim.optional && tz.checkCI("notrim"))
	{
		no_trim_.push_back(anim.texture);
		++tz;
		return true;
	}

	while (!tz.atEnd())
	{
		// Allow decals flag
		if (tz.checkCI("allowdecals"))
		{
			anim.allow_decals = true;
			++tz;
		}

		// Oscillate flag
		else if (tz.checkCI("oscillate"))
		{
			anim.oscillate = true;
			++tz;
		}

		// Random flag
		else if (tz.checkCI("random"))
		{
			anim.random = true;
			++tz;
		}

		// Single frame (PIC)
		else if (tz.checkCI("pic"))
		{
			++tz;

			Frame frame;

			// Index/Name
			if (tz.current().isInteger())
			{
				// Index - find the entry at x-1 below the base entry
				auto idx = tz.current().asInt();
				if (auto e = animationFrame(base_frame, idx); e.valid())
					frame.name = e.name();
				else if (base_frame.valid())
					logWarning(fmt::format("Unable to find texture at index {} for animation {}", idx, anim.texture));
			}
			else
				frame.name = tz.current().text;
			++tz;

			// Tics <duration>
			if (tz.checkCI("tics"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_min = tz.current().asFloat();
				++tz;
			}

			// Rand <min> <max>
			else if (tz.checkCI("rand"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_min = tz.current().asFloat();
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					frame.tics_max = tz.current().asFloat();
				++tz;
			}

			if (!frame.name.empty())
				anim.frames.push_back(frame);
		}

		// Range
		else if (tz.checkCI("range"))
		{
			++tz;

			FrameSource end;
			double      tics_min = 1;
			double      tics_max = -1;

			// End Index/Name
			if (tz.current().isInteger())
			{
				// Index - find the entry at x index after the base entry
				auto idx = tz.current().asInt();
				end      = animationFrame(base_frame, idx);
			}
			else
				end = findFrameSource(tz.current().text, archive, texturex_, anim.type == AnimType::Texture);
			++tz;

			// Tics <duration>
			if (tz.checkCI("tics"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					tics_min = tz.current().asFloat();
				++tz;
			}

			// Rand <min> <max>
			else if (tz.checkCI("rand"))
			{
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					tics_min = tz.current().asFloat();
				++tz;
				if (tz.current().isFloat() || tz.current().isInteger())
					tics_max = tz.current().asFloat();
				++tz;
			}

			// Oscillate flag (ignored)
			if (tz.checkCI("oscillate"))
				++tz;

			// Add each frame in the range
			if (end.valid())
			{
				for (const auto& en : animationRangeNames(base_frame, end))
					anim.frames.push_back({ .name = en, .tics_min = tics_min, .tics_max = tics_max });
			}
			else if (base_frame.valid())
				logWarning(fmt::format("Unable to find end texture for animation {} range", anim.texture));

			anim.range = true;
		}

		else
			break;
	}

	if (anim.frames.empty())
	{
		logWarning(fmt::format("Animation {} has no frames defined, ignoring", anim.texture));
		return false;
	}

	animations_.push_back(anim);

	return true;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS SWITCH definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseSwitch(Tokenizer& tz)
{
	Switch sw;

	++tz; // Skip "switch"

	// Check for game (optional)
	if (tz.checkCI("doom"))
	{
		// Doom game is followed by a version number (1, 2 or 3)
		++tz;
		int ver = -1;
		if (tz.current().isInteger())
			ver = tz.current().asInt();

		if (ver == 1)
			sw.game = SwitchGame::DoomShareware;
		else if (ver == 2)
			sw.game = SwitchGame::DoomRegistered;
		else if (ver == 3)
			sw.game = SwitchGame::Doom2;
		else
		{
			logWarning(
				fmt::format("SWITCH definition has invalid doom version '{}', must be 1, 2 or 3", tz.current().text));
			return false;
		}
		++tz;
	}
	else if (tz.checkCI("heretic"))
	{
		sw.game = SwitchGame::Heretic;
		++tz;
	}
	else if (tz.checkCI("hexen"))
	{
		sw.game = SwitchGame::Hexen;
		++tz;
	}
	else if (tz.checkCI("strife"))
	{
		sw.game = SwitchGame::Strife;
		++tz;
	}
	else if (tz.checkCI("any"))
	{
		sw.game = SwitchGame::Any;
		++tz;
	}
	else
		sw.game = SwitchGame::Any; // No game specified, default to any

	// Base texture
	sw.texture = tz.current().text;
	++tz;

	while (!tz.atEnd())
	{
		// On/off sequence
		if (tz.checkCI("on") || tz.checkCI("off"))
			parseSwitchSequence(tz, sw);

		// Quest
		else if (tz.checkCI("quest"))
		{
			sw.quest = true;
			++tz;
		}

		else
			break;
	}

	switches_.push_back(sw);

	return true;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS WARP/WARP2 definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseWarp(Tokenizer& tz)
{
	Warp warp;
	if (tz.checkCI("warp2"))
		warp.warp2 = true;
	else if (!tz.checkCI("warp"))
		return false;
	++tz; // Skip warp/warp2

	// Type
	if (tz.checkCI("texture"))
		warp.type = AnimType::Texture;
	else if (tz.checkCI("flat"))
		warp.type = AnimType::Flat;
	else
	{
		logWarning(
			fmt::format("WARP/WARP2 definition has invalid type '{}', must be 'texture' or 'flat'", tz.current().text));
		return false;
	}
	++tz;

	// Texture/Flat name
	warp.texture = tz.current().text;
	++tz;

	// Speed (optional)
	if (tz.current().isFloat() || tz.current().isInteger())
	{
		warp.speed = tz.current().asFloat();
		++tz;
	}

	// Allow decals (optional)
	if (tz.checkCI("allowdecals"))
	{
		warp.allow_decals = true;
		++tz;
	}

	warp_.push_back(warp);

	return true;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS ANIMATEDDOOR definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseAnimatedDoor(Tokenizer& tz, const Archive* archive)
{
	AnimatedDoor door;
	++tz; // Skip "animateddoor"

	// Name
	door.texture    = tz.current().text;
	auto base_frame = findFrameSource(door.texture, archive, texturex_, true);
	if (!base_frame.valid())
		logWarning(
			fmt::format(
				"Unable to find base texture for animated door {}, index-based PIC definitions will not be parsed",
				door.texture));
	++tz;

	while (!tz.atEnd())
	{
		// Open sound
		if (tz.checkCI("opensound"))
		{
			++tz;
			door.open_sound = tz.current().text;
			++tz;
		}

		// Close sound
		else if (tz.checkCI("closesound"))
		{
			++tz;
			door.close_sound = tz.current().text;
			++tz;
		}

		// Allow decals flag
		else if (tz.checkCI("allowdecals"))
		{
			++tz;
			door.allow_decals = true;
		}

		// Pic (frame)
		else if (tz.checkCI("pic"))
		{
			++tz;

			// Name/Index
			string frame_name;
			if (tz.current().isInteger())
			{
				// Index - find the entry at x-1 below the base entry
				auto idx = tz.current().asInt();
				if (auto f = animationFrame(base_frame, idx); f.valid())
					frame_name = f.name();
				else if (base_frame.valid())
					logWarning(
						fmt::format("Unable to find texture at index {} for animated door {}", idx, door.texture));
			}
			else
				frame_name = tz.current().text;

			++tz;

			door.frames.push_back(frame_name);
		}

		else
			break;
	}

	if (door.frames.empty())
	{
		logWarning(fmt::format("Animated door {} has no frames defined, ignoring", door.texture));
		return false;
	}

	animated_doors_.push_back(door);

	return true;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS CAMERATEXTURE/CANVASTEXTURE definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseCameraOrCanvasTexture(Tokenizer& tz)
{
	CameraCanvasTexture ctex;

	// Check definition type
	bool canvas = false;
	if (tz.checkCI("canvastexture"))
		canvas = true;
	else if (!tz.checkCI("cameratexture"))
		return false;
	++tz;

	// Name
	ctex.texture = tz.current().text;
	++tz;

	// Width
	if (tz.current().isInteger())
	{
		ctex.width = tz.current().asInt();
		++tz;
	}
	else
	{
		logWarning(
			fmt::format(
				"{} texture {} has invalid width '{}', ignoring",
				canvas ? "Canvas" : "Camera",
				ctex.texture,
				tz.current().text));
		return false;
	}

	// Height
	if (tz.current().isInteger())
	{
		ctex.height = tz.current().asInt();
		++tz;
	}
	else
	{
		logWarning(
			fmt::format(
				"{} texture {} has invalid height '{}', ignoring",
				canvas ? "Canvas" : "Camera",
				ctex.texture,
				tz.current().text));
		return false;
	}

	while (!tz.atEnd())
	{
		// Fit <width> <height>
		if (tz.checkCI("fit"))
		{
			++tz;
			if (tz.current().isInteger())
				ctex.fit_width = tz.current().asInt();
			++tz;
			if (tz.current().isInteger())
				ctex.fit_height = tz.current().asInt();
			++tz;
		}

		// Worldpanning
		else if (tz.checkCI("worldpanning"))
		{
			ctex.world_panning = true;
			++tz;
		}

		else
			break;
	}

	if (canvas)
		canvas_textures_.push_back(ctex);
	else
		camera_textures_.push_back(ctex);

	return true;
}

// -----------------------------------------------------------------------------
// Parses an ANIMDEFS FIRETEXTURE definition from [tz]
// -----------------------------------------------------------------------------
bool Animdefs::parseFireTexture(Tokenizer& tz)
{
	FireTexture ftex;

	++tz; // Skip "firetexture"

	// Name
	ftex.texture = tz.current().text;
	++tz;

	// Tics
	if (!tz.checkCI("tics"))
	{
		logWarning(fmt::format("Fire texture {} has no tics value, ignoring", ftex.texture));
		return false;
	}
	++tz;
	if (tz.current().isInteger())
	{
		ftex.tics = tz.current().asInt();
		++tz;
	}
	else
	{
		logWarning(
			fmt::format("Fire texture {} has invalid tics value '{}', ignoring", ftex.texture, tz.current().text));
		return false;
	}

	while (!tz.atEnd())
	{
		// Allow decals flag
		if (tz.checkCI("allowdecals"))
		{
			ftex.allow_decals = true;
			++tz;
		}

		// Colour <r> <g> <b> <a>
		else if (tz.checkCI("colour"))
		{
			++tz; // Skip "colour"

			// Get 4 tokens for RGBA values
			auto col_tokens = tz.getTokens(4);
			if (col_tokens.size() != 4
				|| !col_tokens[0].isInteger()
				|| !col_tokens[1].isInteger()
				|| !col_tokens[2].isInteger()
				|| !col_tokens[3].isInteger())
			{
				log::warning("Fire texture {} has invalid colour definition, ignoring", ftex.texture);
				return false;
			}

			ftex.colours.emplace_back(
				static_cast<uint8_t>(col_tokens[0].asInt()),
				static_cast<uint8_t>(col_tokens[1].asInt()),
				static_cast<uint8_t>(col_tokens[2].asInt()),
				static_cast<uint8_t>(col_tokens[3].asInt()));
		}

		// Palette <index>
		else if (tz.checkCI("palette"))
		{
			++tz; // Skip "palette"
			if (tz.current().isInteger())
			{
				auto index = tz.current().asInt();
				if (index < 0 || index > 255)
				{
					logWarning(
						fmt::format(
							"Fire texture {} has invalid palette index '{}', ignoring",
							ftex.texture,
							tz.current().text));
					return false;
				}
				ftex.colours.emplace_back(0, 0, 0, 0, -1, std::clamp(index, 0, 255));
			}
			else
			{
				logWarning(
					fmt::format(
						"Fire texture {} has invalid palette index '{}', ignoring", ftex.texture, tz.current().text));
				return false;
			}
			++tz;
		}

		else
			break;
	}

	fire_textures_.push_back(ftex);

	return true;
}

// -----------------------------------------------------------------------------
// Writes all texture/flat animations to [output] in ANIMDEFS format
// -----------------------------------------------------------------------------
void Animdefs::writeAnimations(string& output) const
{
	output += "// Animated Textures & Flats\n";

	vector<string> parts;
	for (const auto& anim : animations_)
	{
		// Type [optional] Name
		parts.clear();
		parts.push_back(
			fmt::format(
				"{}{} {}",
				anim.type == AnimType::Texture ? "texture" : "flat   ",
				anim.optional ? " optional" : "",
				anim.texture));

		// Flags
		if (anim.allow_decals)
			parts.emplace_back("allowdecals");
		if (anim.oscillate)
			parts.emplace_back("oscillate");
		if (anim.random)
			parts.emplace_back("random");

		// Animation
		if (anim.range)
		{
			auto& last_frame = anim.frames.back();
			if (last_frame.tics_max > 0)
				parts.emplace_back(
					fmt::format(
						"range {} rand {} {}", last_frame.asString(), last_frame.tics_min, last_frame.tics_max));
			else
				parts.emplace_back(fmt::format("range {} tics {}", last_frame.asString(), last_frame.tics_min));

			// Range, put all parts on a single line
			for (const auto& part : parts)
				output += part + " ";
			output.pop_back();
		}
		else
		{
			for (const auto& frame : anim.frames)
				parts.emplace_back(framePicDefinition(frame));

			// Not range, put all parts on separate lines
			bool first_line = true;
			for (const auto& part : parts)
			{
				if (!first_line)
					output += "\n\t";
				output += part;
				first_line = false;
			}
		}

		output += '\n';
	}

	output += '\n';
}

// -----------------------------------------------------------------------------
// Writes all switches to [output] in ANIMDEFS format
// -----------------------------------------------------------------------------
void Animdefs::writeSwitches(string& output) const
{
	output += "// Switches\n";

	vector<string> parts;
	for (const auto& sw : switches_)
	{
		parts.clear();

		// Switch [game] [name]
		string game;
		switch (sw.game)
		{
		case SwitchGame::DoomShareware:  game = "doom 1"; break;
		case SwitchGame::DoomRegistered: game = "doom 2"; break;
		case SwitchGame::Doom2:          game = "doom 3"; break;
		case SwitchGame::Heretic:        game = "heretic"; break;
		case SwitchGame::Hexen:          game = "hexen"; break;
		case SwitchGame::Strife:         game = "strife"; break;
		default:                         game = "any"; break;
		}
		parts.push_back(fmt::format("switch {} {}", game, sw.texture));

		// On sequence
		if (!sw.on.empty())
		{
			if (!sw.on_sound.empty())
				parts.push_back(fmt::format("on sound {}", sw.on_sound));
			else
				parts.emplace_back("on");

			for (const auto& frame : sw.on)
				parts.emplace_back(framePicDefinition(frame));
		}

		// Off sequence
		if (!sw.off.empty())
		{
			if (!sw.off_sound.empty())
				parts.push_back(fmt::format("off sound {}", sw.off_sound));
			else
				parts.emplace_back("off");

			for (const auto& frame : sw.off)
				parts.emplace_back(framePicDefinition(frame));
		}

		if (sw.on.size() > 1 || sw.off.size() > 1)
		{
			// On and/or off sequence has multiple frames, put all parts on separate lines
			bool first_line = true;
			for (const auto& part : parts)
			{
				if (!first_line)
					output += "\n\t";
				output += part;
				first_line = false;
			}
		}
		else
		{
			for (const auto& part : parts)
				output += part + " ";
			output.pop_back();
		}

		output += '\n';
	}

	output += '\n';
}




#include "General/Console.h"

CONSOLE_COMMAND(test_animdefs, 0, false)
{
	auto entry = maineditor::currentEntry();
	if (!entry)
		return;

	Animdefs      animdefs;
	ParseIssueLog log;
	if (!animdefs.readAnimdefs(*entry, &log))
		return;

	if (!log.issues().empty())
	{
		log::info("Animdefs parsing issues:");
		log.writeToLog();
	}

	log::info(
		"Loaded {} animations, {} switches, {} warp textures, {} animated doors, {} camera textures, {} fire textures, "
		"and {} no-trim textures from {}",
		animdefs.animations().size(),
		animdefs.switches().size(),
		animdefs.warpTextures().size(),
		animdefs.animatedDoors().size(),
		animdefs.cameraTextures().size(),
		animdefs.fireTextures().size(),
		animdefs.noTrimTextures().size(),
		entry->name());
}

CONSOLE_COMMAND(test_animated, 0, false)
{
	auto entry = maineditor::currentEntry();
	if (!entry)
		return;

	Animdefs animdefs;
	if (!animdefs.readAnimated(*entry))
		return;

	log::info("Loaded {} animations from {}", animdefs.animations().size(), entry->name());

	auto temp = entry->parent()->addNewEntry("ANIMATED", entry->index(), entry->parentDir());
	animdefs.writeAnimated(*temp);
}

CONSOLE_COMMAND(test_switches, 0, false)
{
	auto entry = maineditor::currentEntry();
	if (!entry)
		return;

	Animdefs animdefs;
	if (!animdefs.readSwitches(*entry))
		return;

	log::info("Loaded {} switches from {}", animdefs.switches().size(), entry->name());

	auto temp = entry->parent()->addNewEntry("SWITCHES", entry->index(), entry->parentDir());
	animdefs.writeSwitches(*temp);
}

CONSOLE_COMMAND(test_swantbls, 0, false)
{
	auto entry = maineditor::currentEntry();
	if (!entry)
		return;

	Animdefs animdefs;
	if (!animdefs.readSwantbls(*entry))
		return;

	log::info(
		"Loaded {} animations and {} switches from {}",
		animdefs.animations().size(),
		animdefs.switches().size(),
		entry->name());
}
