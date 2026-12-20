
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    SDataViewCtrl.cpp
// Description: wxDataViewCtrl extension that handles some common extra
//              functionality such as typing to search (in Windows), improved
//              multiple selection (again in Windows), column visibility menus,
//              etc.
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
#include "SDataViewCtrl.h"
#include "UI/State.h"
#include "Utility/StringUtils.h"
#include <wx/headerctrl.h>

using namespace slade;
using namespace ui;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
wxDEFINE_EVENT(EVT_SDVC_COLUMN_RESIZED, wxDataViewEvent);

vector<int> real_chars = {
	'.', ',', '_', '-', '+', '=', '`',  '~', '!', '@', '#', '$', '(',  ')',  '[',
	']', '{', '}', ':', ';', '/', '\\', '<', '>', '?', '^', '&', '\'', '\"',
};


// -----------------------------------------------------------------------------
//
// SDataViewCtrl Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// SDataViewCtrl class constructor
// -----------------------------------------------------------------------------
SDataViewCtrl::SDataViewCtrl(wxWindow* parent, long style) :
	wxDataViewCtrl{ parent, -1, {}, {}, style },
	column_resize_check_timer_{ this }
{
	// Update column width UI state vars when possible/needed
#ifdef __WXMSW__
	// On Windows we can get the header control and handle the column size event
	CallAfter(
		[this]
		{
			auto* header = GenericGetHeader();
			if (!header)
			{
				log::warning("SDataViewCtrl: Failed to get header control, column resize events won't be detected");
				return;
			}

			header->Bind(
				wxEVT_HEADER_END_RESIZE,
				[this](wxHeaderCtrlEvent& e)
				{
					auto col = GetColumn(e.GetColumn());
					if (col == lastVisibleColumn())
						return; // Ignore last column - is stretched

					onColumnResized(col);
					wxDataViewEvent de{ EVT_SDVC_COLUMN_RESIZED, this, col };
					ProcessWindowEvent(de);
					onAnyColumnResized();
				});

			// Double-clicking a column separator to autosize doesn't send
			// wxEVT_HEADER_END_RESIZE, so it needs to be handled separately
			header->Bind(
				wxEVT_HEADER_SEPARATOR_DCLICK,
				[this](wxHeaderCtrlEvent& e)
				{
					e.Skip();

					auto col = GetColumn(e.GetColumn());
					if (col == lastVisibleColumn())
						return; // Ignore last column - is stretched

					CallAfter(
						[this, col]
						{
							onColumnResized(col);
							wxDataViewEvent de{ EVT_SDVC_COLUMN_RESIZED, this, col };
							ProcessWindowEvent(de);
							onAnyColumnResized();
						});
				});
		});
#else
	// On Linux/Mac we don't have any way to know if a column is resized so check for column size changes on a timer
	Bind(
		wxEVT_TIMER,
		[this](wxTimerEvent&)
		{
			auto max     = GetColumnPosition(lastVisibleColumn()) - 1; // Ignore last column - is stretched
			auto resized = false;
			for (int i = 0; i <= max; ++i)
			{
				auto col   = GetColumn(i);
				auto index = col->GetModelColumn();

				if (!col->IsHidden() && col->GetWidth() != column_widths_[index])
				{
					column_widths_[index] = col->GetWidth();
					onColumnResized(col);
					resized = true;
					wxDataViewEvent de{ EVT_SDVC_COLUMN_RESIZED, this, col };
					ProcessWindowEvent(de);
				}
			}

			if (resized)
				onAnyColumnResized();
		});
	column_resize_check_timer_.Start(250);
#endif

#ifdef __WXMSW__
	// Keypress event
	Bind(
		wxEVT_CHAR,
		[this](wxKeyEvent& e)
		{
			// Custom handling for shift+up/down
			if (e.ShiftDown())
			{
				int from_row = multi_select_base_index_;

				// Get row to select to
				// TODO: Handle PgUp/PgDn as well?
				int to_row;
				switch (e.GetKeyCode())
				{
				case WXK_DOWN: to_row = GetRowByItem(GetCurrentItem()) + 1; break;
				case WXK_UP:   to_row = GetRowByItem(GetCurrentItem()) - 1; break;
				default:
					// Not up or down arrow, do default handling
					e.Skip();
					return;
				}

				// Get new item to focus
				auto new_current_item = GetItemByRow(to_row);
				if (!new_current_item.IsOk())
				{
					e.Skip();
					return;
				}

				// Ensure valid range
				if (from_row > to_row)
					std::swap(from_row, to_row);

				// Get items to select
				wxDataViewItemArray items;
				for (int i = from_row; i <= to_row; ++i)
					items.Add(GetItemByRow(i));

				// Set new selection
				SetSelections(items);
				SetCurrentItem(new_current_item);

				// Trigger selection change event
				wxDataViewEvent de;
				de.SetEventType(wxEVT_DATAVIEW_SELECTION_CHANGED);
				ProcessWindowEvent(de);

				return;
			}

			// Search
			if (e.GetModifiers() == 0 && search_model_column_ >= 0)
			{
				if (searchChar(e.GetKeyCode()))
					return;
			}

			e.Skip();
		});

	Bind(
		wxEVT_DATAVIEW_SELECTION_CHANGED,
		[this](wxDataViewEvent& e)
		{
			if (GetSelectedItemsCount() == 1)
				multi_select_base_index_ = GetRowByItem(GetSelection());

			// Clear search string if selection change wasn't a result of searching
			if (e.GetString().Cmp(wxS("search")))
				search_.clear();

			e.Skip();
		});

	Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& e) { search_.clear(); });
#endif
}

// -----------------------------------------------------------------------------
// SDataViewCtrl class destructor
// -----------------------------------------------------------------------------
SDataViewCtrl::~SDataViewCtrl() = default;

// -----------------------------------------------------------------------------
// Returns the last visible column
// -----------------------------------------------------------------------------
wxDataViewColumn* SDataViewCtrl::lastVisibleColumn() const
{
	for (int i = static_cast<int>(GetColumnCount()) - 1; i >= 0; --i)
		if (!GetColumn(i)->IsHidden())
			return GetColumn(i);

	return nullptr;
}

// -----------------------------------------------------------------------------
// Enables and sets up the header right-click context menu, which allows
// toggling visibility of registered columns (except where always_visible =
// true) and resetting sorting
// -----------------------------------------------------------------------------
void SDataViewCtrl::enableHeaderContextMenu()
{
	// Right-click on header: show column visibility + reset sorting menu
	Bind(
		wxEVT_DATAVIEW_COLUMN_HEADER_RIGHT_CLICK,
		[this](wxDataViewEvent& e)
		{
			wxMenu menu;
			menu.Append(id_reset_sorting_, wxS("Reset Sorting"));
			menu.AppendSeparator();

			for (auto& cs : columns_state_)
				if (cs.column && !cs.always_visible)
					appendColumnToggleItem(menu, cs.column->GetModelColumn());

			PopupMenu(&menu);
			e.Skip();
		});

	// Handle menu item selections
	Bind(
		wxEVT_MENU,
		[this](wxCommandEvent& e)
		{
			if (e.GetId() == id_reset_sorting_)
				resetSorting();
			else if (modelColumnIndex(e.GetId()) != wxNOT_FOUND)
			{
				toggleColumnVisibility(e.GetId());
				restoreColumnWidths();
			}
			else
			{
				e.Skip();
				return;
			}

			saveSortState();
		});
}

// -----------------------------------------------------------------------------
// Adds a column of [type] to the view, linked to [model_column] in the model,
// with given [title] and initial [width].
// Optionally, a [state_id] can be provided to automatically save/restore the
// column's width and visibility state to the program database.
// [state_id] is used as a prefix for the state property names (eg. state_id
// "Col1" will use "Col1Width" and "Col1Visible")
// -----------------------------------------------------------------------------
wxDataViewColumn* SDataViewCtrl::addColumn(
	ColumnType       type,
	int              model_column,
	string_view      title,
	int              width,
	string_view      state_id,
	ColumnVisibility visibility,
	bool             editable)
{
	wxDataViewColumn* column = nullptr;

	auto colstyle = wxDATAVIEW_COL_SORTABLE | wxDATAVIEW_COL_RESIZABLE;
	if (visibility == ColumnVisibility::Hidden)
		colstyle |= wxDATAVIEW_COL_HIDDEN;

	auto cellmode = editable ? wxDATAVIEW_CELL_EDITABLE : wxDATAVIEW_CELL_INERT;

	switch (type)
	{
	case ColumnType::Text:
		column = AppendTextColumn(
			wxString::FromUTF8(title.data(), title.size()),
			model_column,
			cellmode,
			FromDIP(width),
			wxALIGN_NOT,
			colstyle);
		break;
	case ColumnType::IconAndText:
		column = AppendIconTextColumn(
			wxString::FromUTF8(title.data(), title.size()),
			model_column,
			cellmode,
			FromDIP(width),
			wxALIGN_NOT,
			colstyle);
		break;
	case ColumnType::Toggle:
		column = AppendToggleColumn(
			wxString::FromUTF8(title.data(), title.size()),
			model_column,
			cellmode,
			FromDIP(width),
			wxALIGN_CENTER,
			colstyle);
		break;
	default: return nullptr;
	}

	if (!state_id.empty())
	{
		columns_state_.push_back(
			ColumnDef{ .column         = column,
					   .id             = string{ state_id },
					   .always_visible = visibility == ColumnVisibility::AlwaysVisible });

		if (!hasSavedState(fmt::format("{}Width", state_id)))
			saveStateInt(fmt::format("{}Width", state_id), width);

		if (visibility != ColumnVisibility::AlwaysVisible && !hasSavedState(fmt::format("{}Visible", state_id)))
			saveStateBool(fmt::format("{}Visible", state_id), visibility == ColumnVisibility::Visible);
	}

	return column;
}

// -----------------------------------------------------------------------------
// Resets sorting to the default state (ie. no columns selected for sorting)
// -----------------------------------------------------------------------------
void SDataViewCtrl::resetSorting()
{
	for (unsigned c = 0; c < GetColumnCount(); ++c)
		if (GetColumn(c)->IsSortKey())
			GetColumn(c)->UnsetAsSortKey();
#ifdef __WXGTK__
	GetColumn(0)->SetSortOrder(true);
#else
	if (GetColumn(0)->IsSortKey())
		GetColumn(0)->UnsetAsSortKey();
#endif
	GetModel()->Resort();

	wxDataViewEvent de;
	de.SetEventType(wxEVT_DATAVIEW_COLUMN_SORTED);
	ProcessWindowEvent(de);
}

// -----------------------------------------------------------------------------
// Adds a check item to [menu] for showing/hiding a column [col_model]
// -----------------------------------------------------------------------------
void SDataViewCtrl::appendColumnToggleItem(wxMenu& menu, int col_model) const
{
	for (unsigned i = 0; i < GetColumnCount(); ++i)
	{
		auto* col = GetColumn(i);
		if (col->GetModelColumn() == col_model)
		{
			menu.AppendCheckItem(
					col_model, col->GetTitle(), WX_FMT("Show the {} column", col->GetTitle().utf8_string()))
				->Check(col->IsShown());

			return;
		}
	}
}

// -----------------------------------------------------------------------------
// Toggles visibility of column [col_model] (column index in model) and saves
// the new state to UI state
// -----------------------------------------------------------------------------
void SDataViewCtrl::toggleColumnVisibility(int col_model) const
{
	auto* column = GetColumn(modelColumnIndex(col_model));

	column->SetHidden(!column->IsHidden());

	for (const auto& cs : columns_state_)
		if (cs.column->GetModelColumn() == col_model && !cs.id.empty())
		{
			saveStateBool(fmt::format("{}Visible", cs.id), column->IsShown());
			return;
		}
}

// -----------------------------------------------------------------------------
// Sets [column]'s [width] (column index in view)
// -----------------------------------------------------------------------------
void SDataViewCtrl::setColumnWidth(wxDataViewColumn* column, int width) const
{
	if (!column || column->IsHidden())
		return;

	column->SetWidth(column == lastVisibleColumn() ? 0 : width);
}

// -----------------------------------------------------------------------------
// Sets [col_model]'s [width] (column index in model)
// -----------------------------------------------------------------------------
void SDataViewCtrl::setColumnWidth(int col_model, int width) const
{
	setColumnWidth(GetColumn(modelColumnIndex(col_model)), width);
}

// -----------------------------------------------------------------------------
// Returns the index of the column for model column index [model_column]
// -----------------------------------------------------------------------------
int SDataViewCtrl::modelColumnIndex(int model_column) const
{
	const int count = GetColumnCount();
	for (int index = 0; index < count; index++)
	{
		wxDataViewColumn* column = GetColumn(index);
		if (column->GetModelColumn() == model_column)
			return index;
	}
	return wxNOT_FOUND;
}

// -----------------------------------------------------------------------------
// Loads width/visibility state for all registered columns from UI state,
// associated with [archive] if given (or stateArchive() otherwise)
// -----------------------------------------------------------------------------
void SDataViewCtrl::loadColumnState(const Archive* archive)
{
	if (!archive)
		archive = stateArchive();

	for (auto& cs : columns_state_)
	{
		if (!cs.column || cs.id.empty())
			continue;

		// Visibility (unless always visible)
		if (!cs.always_visible && hasSavedState(fmt::format("{}Visible", cs.id), archive, true))
			cs.column->SetHidden(!getStateBool(fmt::format("{}Visible", cs.id), archive));

		// Width
		if (auto width = getStateInt(fmt::format("{}Width", cs.id), archive); width > 0)
			cs.column->SetWidth(FromDIP(width));
	}
}

// -----------------------------------------------------------------------------
// Restores the currently visible registered columns' widths from UI state,
// associated with [archive] if given (or stateArchive() otherwise).
// The current last visible column is excluded since it stretches to fill
// -----------------------------------------------------------------------------
void SDataViewCtrl::restoreColumnWidths(const Archive* archive)
{
	if (!archive)
		archive = stateArchive();

	auto* last_col = lastVisibleColumn();

	Freeze();
	for (auto& cs : columns_state_)
	{
		if (!cs.column || !cs.column->IsShown())
			continue;

		if (cs.column == last_col)
		{
			cs.column->SetWidth(0);
			continue;
		}

		if (!cs.id.empty())
			if (auto width = getStateInt(fmt::format("{}Width", cs.id), archive); width > 0)
				cs.column->SetWidth(FromDIP(width));
	}
	Thaw();
}

// -----------------------------------------------------------------------------
// Loads the sort column/order from UI state properties [prop_sort_column] and
// [prop_sort_descending], associated with [archive] if given (or
// stateArchive() otherwise)
// -----------------------------------------------------------------------------
void SDataViewCtrl::loadSortState(const Archive* archive)
{
	if (prop_sort_column_.empty() || prop_sort_descending_.empty())
		return;

	if (!archive)
		archive = stateArchive();

	if (!hasSavedState(prop_sort_column_, archive))
		return;

	auto sort_column     = getStateInt(prop_sort_column_, archive);
	auto sort_descending = getStateBool(prop_sort_descending_, archive);

	for (auto& cs : columns_state_)
		if (cs.column && cs.column->GetModelColumn() == sort_column)
		{
			cs.column->SetSortOrder(!sort_descending);
			break;
		}

	if (auto* model = GetModel())
		model->Resort();
}

// -----------------------------------------------------------------------------
// Saves the current sort column/order to UI state properties
// [prop_sort_column] and [prop_sort_descending], associated with [archive] if
// given (or stateArchive() otherwise).
// -----------------------------------------------------------------------------
void SDataViewCtrl::saveSortState(const Archive* archive) const
{
	if (prop_sort_column_.empty() || prop_sort_descending_.empty())
		return;

	if (!archive)
		archive = stateArchive();

	int  sort_column     = -1;
	bool sort_descending = false;
	for (auto& cs : columns_state_)
		if (cs.column && cs.column->IsSortKey())
		{
			sort_column     = cs.column->GetModelColumn();
			sort_descending = !cs.column->IsSortOrderAscending();
			break;
		}

	saveStateInt(prop_sort_column_, sort_column, archive);
	saveStateBool(prop_sort_descending_, sort_descending, archive);
}

// -----------------------------------------------------------------------------
// Default handling for when any column is resized - saves the new width(s) of
// registered columns to UI state (excluding the current last visible column,
// since it stretches to fill)
// -----------------------------------------------------------------------------
void SDataViewCtrl::onAnyColumnResized()
{
	if (columns_state_.empty())
		return;

	auto* archive  = stateArchive();
	auto* last_col = lastVisibleColumn();

	for (auto& cs : columns_state_)
	{
		if (!cs.column || cs.column == last_col || !cs.column->IsShown())
			continue;

		auto width = ToDIP(cs.column->GetWidth());

		if (!cs.id.empty())
			saveStateInt(fmt::format("{}Width", cs.id), width, archive, true);
	}
}

#ifdef __WXMSW__
// -----------------------------------------------------------------------------
// Beginning from [index_start], finds and selects the first item which matches
// the internal search_ string on search_model_column_.
// Returns true if a match was found
// -----------------------------------------------------------------------------
bool SDataViewCtrl::lookForSearchItemFrom(int index_start)
{
	long               index = index_start;
	wxVariant          value;
	wxString           val_string;
	wxDataViewIconText val_dvit;

	while (true)
	{
		auto item = GetItemByRow(index);
		if (!item.IsOk())
			break;

		// Get column text
		GetModel()->GetValue(value, item, search_model_column_);
		if (value.GetType() == wxS("string"))
			val_string = value.GetString();
		else if (value.GetType() == wxS("wxDataViewIconText"))
		{
			val_dvit << value;
			val_string = val_dvit.GetText();
		}

		if (strutil::startsWithCI(val_string.utf8_string(), search_))
		{
			// Matches, update selection+focus
			wxDataViewItemArray items;
			items.Add(item);
			SetSelections(items);
			SetCurrentItem(item);
			EnsureVisible(item);
			return true;
		}

		++index;
	}

	// Didn't get any match
	return false;
}

// -----------------------------------------------------------------------------
// Adds [key_code] to the current internal search string (if valid) and performs
// quick search.
// Returns false if the key was not a 'real' character usable for searching
// -----------------------------------------------------------------------------
bool SDataViewCtrl::searchChar(int key_code)
{
	// Check the key pressed is actually a character (a-z, 0-9 etc)
	bool real_char = false;
	if (key_code >= 'a' && key_code <= 'z') // Lowercase
		real_char = true;
	else if (key_code >= 'A' && key_code <= 'Z') // Uppercase
		real_char = true;
	else if (key_code >= '0' && key_code <= '9') // Number
		real_char = true;
	else
	{
		for (int elist_char : real_chars)
		{
			if (key_code == elist_char)
			{
				real_char = true;
				break;
			}
		}
	}

	if (!real_char)
	{
		search_.clear();
		return false;
	}

	// Get currently focused item (or first if nothing is focused)
	auto index = GetRowByItem(GetCurrentItem());
	if (index < 0)
		index = 0;

	// Build search string
	search_ += static_cast<char>(key_code);

	// Find matching item, beginning from current item
	// If no match found, try again from the top
	auto found = true;
	if (!lookForSearchItemFrom(index))
		found = lookForSearchItemFrom(0);

	// No match, continue from next item with fresh search string
	if (!found)
	{
		search_.clear();
		search_ += static_cast<char>(key_code);
		found = lookForSearchItemFrom(index + 1);
		if (!found)
			found = lookForSearchItemFrom(0);
	}

	if (found)
	{
		// Trigger selection change event
		wxDataViewEvent de;
		de.SetEventType(wxEVT_DATAVIEW_SELECTION_CHANGED);
		de.SetString(wxS("search"));
		ProcessWindowEvent(de);
	}

	return true;
}
#endif
