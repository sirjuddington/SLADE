
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    UnusedTexturesModel.cpp
// Description: Model for the unused textures wxDataViewCtrl in the unused
//              texture cleanup dialog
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
#include "UnusedTexturesModel.h"
#include "Archive/ArchiveEntry.h"
#include "UI/UI.h"

using namespace slade;


// -----------------------------------------------------------------------------
//
// UnusedTexturesModel Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Returns true if the model is empty
// -----------------------------------------------------------------------------
bool UnusedTexturesModel::empty() const
{
	if (unused_tex_.empty())
		return true;

	for (const auto& ut : unused_tex_)
		if (ut.source && ut.type != UnusedTexture::Type::TextureX)
			return false;

	return true;
}

// -----------------------------------------------------------------------------
// Returns true if any items are checked for removal
// -----------------------------------------------------------------------------
bool UnusedTexturesModel::hasCheckedItems() const
{
	for (const auto& ut : unused_tex_)
		if (ut.source && ut.type != UnusedTexture::Type::TextureX && ut.remove)
			return true;

	return false;
}

// -----------------------------------------------------------------------------
// Clears all unused textures from the model
// -----------------------------------------------------------------------------
void UnusedTexturesModel::clear()
{
	unused_tex_.clear();
	Cleared();
}

// -----------------------------------------------------------------------------
// Adds unused CTextures [unused_tex] from the given [texturex] entry
// -----------------------------------------------------------------------------
void UnusedTexturesModel::addUnusedCTextures(const ArchiveEntry* texturex, const vector<string>& unused_tex)
{
	if (unused_tex.empty())
		return;

	// Add root TEXTUREx item
	unused_tex_.push_back(
		{
			.type   = UnusedTexture::Type::TextureX,
			.name   = texturex->name(),
			.index  = 0,
			.source = texturex,
			.remove = true,
		});

	for (const auto& name : unused_tex)
		unused_tex_.push_back(
			{ .type = UnusedTexture::Type::CTexture, .name = name, .index = 0, .source = texturex, .remove = true });
}

// -----------------------------------------------------------------------------
// Adds unused standalone textures [unused_tex]
// -----------------------------------------------------------------------------
void UnusedTexturesModel::addUnusedSATextures(const vector<ArchiveEntry*>& unused_tex)
{
	if (unused_tex.empty())
		return;

	// Add root StandaloneTexture item
	unused_tex_.push_back(
		{ .type   = UnusedTexture::Type::StandaloneTexture,
		  .name   = string{ "Standalone Textures" },
		  .index  = 0,
		  .source = nullptr,
		  .remove = true });

	for (const auto& entry : unused_tex)
		unused_tex_.push_back(
			{ .type   = UnusedTexture::Type::StandaloneTexture,
			  .name   = string{ entry->nameNoExt() },
			  .index  = 0,
			  .source = entry,
			  .remove = true });
}

// -----------------------------------------------------------------------------
// Adds unused flats [unused_tex]
// -----------------------------------------------------------------------------
void UnusedTexturesModel::addUnusedFlats(const vector<ArchiveEntry*>& unused_tex)
{
	if (unused_tex.empty())
		return;

	// Add root Flat item
	unused_tex_.push_back(
		{ .type   = UnusedTexture::Type::Flat,
		  .name   = string{ "Flats" },
		  .index  = 0,
		  .source = nullptr,
		  .remove = true });

	for (const auto& entry : unused_tex)
		unused_tex_.push_back(
			{ .type   = UnusedTexture::Type::Flat,
			  .name   = string{ entry->nameNoExt() },
			  .index  = 0,
			  .source = entry,
			  .remove = true });
}

// -----------------------------------------------------------------------------
// Adds unused patches [unused_tex]
// -----------------------------------------------------------------------------
void UnusedTexturesModel::addUnusedPatches(const vector<ArchiveEntry*>& unused_tex)
{
	if (unused_tex.empty())
		return;

	// Add root Patch item
	unused_tex_.push_back(
		{ .type   = UnusedTexture::Type::Patch,
		  .name   = string{ "Patches" },
		  .index  = 0,
		  .source = nullptr,
		  .remove = true });

	for (const auto& entry : unused_tex)
		unused_tex_.push_back(
			{ .type   = UnusedTexture::Type::Patch,
			  .name   = string{ entry->nameNoExt() },
			  .index  = 0,
			  .source = entry,
			  .remove = true });
}

// -----------------------------------------------------------------------------
// Returns a list of CTexture names selected for removal from the given
// [texturex] entry
// -----------------------------------------------------------------------------
vector<string> UnusedTexturesModel::texturesToRemove(const ArchiveEntry* texturex) const
{
	vector<string> to_remove;
	for (const auto& texture : unused_tex_)
		if (texture.source == texturex && texture.type == UnusedTexture::Type::CTexture && texture.remove)
			to_remove.push_back(texture.name);
	return to_remove;
}

// -----------------------------------------------------------------------------
// Returns a list of selected standalone textures to remove
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTexturesModel::standaloneTexturesToRemove() const
{
	vector<ArchiveEntry*> to_remove;
	for (const auto& texture : unused_tex_)
		if (texture.source && texture.type == UnusedTexture::Type::StandaloneTexture && texture.remove)
			to_remove.push_back(const_cast<ArchiveEntry*>(texture.source));
	return to_remove;
}

// -----------------------------------------------------------------------------
// Returns a list of selected flats to remove
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTexturesModel::flatsToRemove() const
{
	vector<ArchiveEntry*> to_remove;
	for (const auto& texture : unused_tex_)
		if (texture.source && texture.type == UnusedTexture::Type::Flat && texture.remove)
			to_remove.push_back(const_cast<ArchiveEntry*>(texture.source));
	return to_remove;
}

// -----------------------------------------------------------------------------
// Returns a list of selected patches to remove
// -----------------------------------------------------------------------------
vector<ArchiveEntry*> UnusedTexturesModel::patchesToRemove() const
{
	vector<ArchiveEntry*> to_remove;
	for (const auto& texture : unused_tex_)
		if (texture.source && texture.type == UnusedTexture::Type::Patch && texture.remove)
			to_remove.push_back(const_cast<ArchiveEntry*>(texture.source));
	return to_remove;
}

// -----------------------------------------------------------------------------
// Removes all checked items from the model
// -----------------------------------------------------------------------------
void UnusedTexturesModel::removeCheckedItems()
{
	std::erase_if(
		unused_tex_,
		[](const UnusedTexture& ut) { return ut.source && ut.type != UnusedTexture::Type::TextureX && ut.remove; });
	Cleared();
}

// -----------------------------------------------------------------------------
// Gets the value for the given [item] and column
// -----------------------------------------------------------------------------
void UnusedTexturesModel::GetValue(wxVariant& variant, const wxDataViewItem& item, unsigned int col) const
{
	auto ut = static_cast<UnusedTexture*>(item.GetID());
	switch (static_cast<Column>(col))
	{
	case Column::Name:   variant = wxString::FromUTF8(ut->name); break;
	case Column::Remove: variant = ut->remove; break;
	default:             break;
	}
}

// -----------------------------------------------------------------------------
// Gets the attributes for the given [item] and column
// -----------------------------------------------------------------------------
bool UnusedTexturesModel::GetAttr(const wxDataViewItem& item, unsigned int col, wxDataViewItemAttr& attr) const
{
	auto ut = static_cast<UnusedTexture*>(item.GetID());
	if (col == 0 && !ut->remove && !IsContainer(item))
		attr.SetColour(wxSystemSettings().GetColour(wxSYS_COLOUR_GRAYTEXT));

	if (IsContainer(item))
		attr.SetBold(true);

	return wxDataViewModel::GetAttr(item, col, attr);
}

// -----------------------------------------------------------------------------
// Sets the value for the given [item] and column
// -----------------------------------------------------------------------------
bool UnusedTexturesModel::SetValue(const wxVariant& variant, const wxDataViewItem& item, unsigned int col)
{
	// Texture
	if (col == 0)
		return false;

	// Delete/Remove column
	if (col == 1)
	{
		auto ut    = static_cast<UnusedTexture*>(item.GetID());
		ut->remove = variant.GetBool();

		// Apply to child items if this is a container
		if (IsContainer(item))
		{
			wxDataViewItemArray children;
			GetChildren(item, children);
			for (auto& child : children)
			{
				auto ut_child    = static_cast<UnusedTexture*>(child.GetID());
				ut_child->remove = ut->remove;
			}
			ItemsChanged(children);
		}

		return true;
	}

	return false; // Column not handled
}

// -----------------------------------------------------------------------------
// Gets the parent item for the given [item]
// -----------------------------------------------------------------------------
wxDataViewItem UnusedTexturesModel::GetParent(const wxDataViewItem& item) const
{
	switch (const auto ut = static_cast<UnusedTexture*>(item.GetID()); ut->type)
	{
	case UnusedTexture::Type::TextureX: return {}; // TextureX list is a root item
	case UnusedTexture::Type::CTexture:
	{
		// Find TextureX item with same source
		for (auto& ut2 : unused_tex_)
			if (ut2.type == UnusedTexture::Type::TextureX && ut2.source == ut->source)
				return wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) };
		break;
	}
	case UnusedTexture::Type::StandaloneTexture:
	{
		if (!ut->source)
			return {}; // Root StandaloneTexture item

		// Find StandaloneTexture item with null source
		for (auto& ut2 : unused_tex_)
			if (ut2.type == UnusedTexture::Type::StandaloneTexture && ut2.source == nullptr)
				return wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) };
		break;
	}
	case UnusedTexture::Type::Flat:
	{
		if (!ut->source)
			return {}; // Root Flat item

		// Find Flat item with null source
		for (auto& ut2 : unused_tex_)
			if (ut2.type == UnusedTexture::Type::Flat && ut2.source == nullptr)
				return wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) };
		break;
	}
	case UnusedTexture::Type::Patch:
	{
		if (!ut->source)
			return {}; // Root Patch item

		// Find Patch item with null source
		for (auto& ut2 : unused_tex_)
			if (ut2.type == UnusedTexture::Type::Patch && ut2.source == nullptr)
				return wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) };
		break;
	}
	default: break;
	}

	return {}; // Unknown type or parent not found
}

// -----------------------------------------------------------------------------
// Returns true if the given [item] is a container
// -----------------------------------------------------------------------------
bool UnusedTexturesModel::IsContainer(const wxDataViewItem& item) const
{
	if (!item.IsOk())
		return true;

	wxDataViewItemArray children;
	switch (const auto ut = static_cast<UnusedTexture*>(item.GetID()); ut->type)
	{
	case UnusedTexture::Type::TextureX:          return GetChildren(item, children) > 0;
	case UnusedTexture::Type::CTexture:          return false;
	case UnusedTexture::Type::StandaloneTexture: return ut->source == nullptr && GetChildren(item, children) > 0;
	case UnusedTexture::Type::Flat:              return ut->source == nullptr && GetChildren(item, children) > 0;
	case UnusedTexture::Type::Patch:             return ut->source == nullptr && GetChildren(item, children) > 0;
	default:                                     return false;
	}
}

// -----------------------------------------------------------------------------
// Adds the children of the given [item] to [children] and returns the count
// -----------------------------------------------------------------------------
unsigned int UnusedTexturesModel::GetChildren(const wxDataViewItem& item, wxDataViewItemArray& children) const
{
	if (!item.IsOk())
	{
		// Root items
		for (auto& ut : unused_tex_)
			if (IsContainer(wxDataViewItem{ const_cast<UnusedTexture*>(&ut) }))
				children.Add(wxDataViewItem{ const_cast<UnusedTexture*>(&ut) });
		return children.GetCount();
	}

	switch (const auto ut = static_cast<UnusedTexture*>(item.GetID()); ut->type)
	{
	case UnusedTexture::Type::TextureX:
		// All CTexture items with same source
		for (auto& ut2 : unused_tex_)
			if (ut2.type == UnusedTexture::Type::CTexture && ut2.source == ut->source)
				children.Add(wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) });
		break;
	case UnusedTexture::Type::StandaloneTexture:
		// All StandaloneTexture items with non-null source
		if (ut->source == nullptr)
			for (auto& ut2 : unused_tex_)
				if (ut2.type == UnusedTexture::Type::StandaloneTexture && ut2.source != nullptr)
					children.Add(wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) });
		break;
	case UnusedTexture::Type::Flat:
		// All Flat items with non-null source
		if (ut->source == nullptr)
			for (auto& ut2 : unused_tex_)
				if (ut2.type == UnusedTexture::Type::Flat && ut2.source != nullptr)
					children.Add(wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) });
		break;
	case UnusedTexture::Type::Patch:
		// All Patch items with non-null source
		if (ut->source == nullptr)
			for (auto& ut2 : unused_tex_)
				if (ut2.type == UnusedTexture::Type::Patch && ut2.source != nullptr)
					children.Add(wxDataViewItem{ const_cast<UnusedTexture*>(&ut2) });
		break;
	default: break;
	}

	return children.GetCount();
}
