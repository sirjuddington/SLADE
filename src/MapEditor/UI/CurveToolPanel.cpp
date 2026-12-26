// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
// Copyright(C) 2026 Ralf Gerlich
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    CurveToolPanel.cpp
// Description: A bar that shows the options for the curve tool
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
#include "CurveToolPanel.h"
#include "MapEditor/Edit/CurveTool.h"
#include "MapEditor/Edit/CurveToolController.h"
#include "MapEditor/MapEditContext.h"
#include "MapEditor/MapEditor.h"
#include "UI/Layout.h"
#include "UI/WxUtils.h"
#include <wx/numformatter.h>

using namespace slade;


// -----------------------------------------------------------------------------
//
// External Variables
//
// -----------------------------------------------------------------------------
EXTERN_CVAR(Bool, curve_circular)
EXTERN_CVAR(Bool, curve_flip)
EXTERN_CVAR(Int, curve_split_count)
EXTERN_CVAR(Float, curve_distance)
EXTERN_CVAR(Float, curve_angle)


// -----------------------------------------------------------------------------
//
// CurveToolPanel Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// CurveToolPanel class constructor
// -----------------------------------------------------------------------------
CurveToolPanel::CurveToolPanel(wxWindow* parent, mapeditor::CurveToolController* controller) : wxPanel{ parent, -1 }
{
	auto lh = ui::LayoutHelper(this);

	wxFloatingPointValidator<double> val_distance(1, nullptr, wxNUM_VAL_NO_TRAILING_ZEROES);
	wxFloatingPointValidator<double> val_angle(2, nullptr, wxNUM_VAL_NO_TRAILING_ZEROES);

	val_distance.SetMin(0);
	val_distance.SetPrecision(1);
	val_angle.SetMin(1);
	val_angle.SetMax(180);
	val_angle.SetPrecision(3);

	// Controls
	choice_shape_   = new wxChoice(this, wxID_ANY);
	check_flip_     = new wxCheckBox(this, wxID_ANY, wxS("Flip Side(s)"));
	split_count_    = new wxSpinCtrl(this, wxID_ANY);
	text_angle_     = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, val_angle);
	panel_distance_ = new wxPanel(this);
	text_distance_  = new wxTextCtrl(
		panel_distance_, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, val_distance);

	// Additional configuration of controls
	choice_shape_->Append(wxS("Ellipse"));
	choice_shape_->Append(wxS("Circle"));
	split_count_->SetRange(1, 1000);

	// Connect update handler
	choice_shape_->Bind(wxEVT_CHOICE, &CurveToolPanel::onShapeChanged, this);
	check_flip_->Bind(wxEVT_CHECKBOX, &CurveToolPanel::onChanged, this);
	split_count_->Bind(wxEVT_SPINCTRL, &CurveToolPanel::onChanged, this);
	text_distance_->Bind(wxEVT_TEXT, &CurveToolPanel::onChanged, this);
	text_angle_->Bind(wxEVT_TEXT, &CurveToolPanel::onChanged, this);

	// Connect config update handler
	config_connection_ = controller->config_changed.connect(&CurveToolPanel::loadValues, this);

	// Layout
	sizer_main_ = new wxBoxSizer(wxHORIZONTAL);
	SetSizer(sizer_main_);

	sizer_main_->Add(
		wxutil::createLabelHBox(this, "Number of Splits:", split_count_), lh.sfWithLargeBorder(0, wxRIGHT).Expand());
	sizer_main_->Add(check_flip_, lh.sfWithLargeBorder(0, wxRIGHT).CenterVertical());
	sizer_main_->Add(wxutil::createLabelHBox(this, "Angle:", text_angle_), lh.sfWithLargeBorder(0, wxRIGHT).Expand());
	sizer_main_->Add(wxutil::createLabelHBox(this, "Shape:", choice_shape_), lh.sfWithLargeBorder(0, wxRIGHT).Expand());

	// Panel for distance with label
	auto* sizer_distance = new wxBoxSizer(wxHORIZONTAL);
	panel_distance_->SetSizer(sizer_distance);
	sizer_distance->Add(
		wxutil::createLabelHBox(panel_distance_, "Distance:", text_distance_),
		lh.sfWithLargeBorder(0, wxRIGHT).Expand());

	// Load current values
	loadValues();

	// Perform layout with all items
	showOptions(false);
	wxWindowBase::SetMinSize(GetBestSize());

	// Show only actual items
	showOptions(curve_circular);
}

// -----------------------------------------------------------------------------
// Show or hide the panel
// -----------------------------------------------------------------------------
bool CurveToolPanel::Show(bool show)
{
	if (!wxPanel::Show(show))
		return false;

	if (show)
	{
		loadValues();
		showOptions(curve_circular);
	}

	return true;
}

// -----------------------------------------------------------------------------
// Update configuration and display when values change
// -----------------------------------------------------------------------------
void CurveToolPanel::onChanged(wxCommandEvent&)
{
	storeValues();
	mapeditor::editContext().curveTool().update();
	mapeditor::forceRefresh();
}

// -----------------------------------------------------------------------------
// Update configuration and display when shape selection changes
// -----------------------------------------------------------------------------
void CurveToolPanel::onShapeChanged(wxCommandEvent&)
{
	storeValues();
	showOptions(curve_circular);
	mapeditor::editContext().curveTool().update();
	mapeditor::forceRefresh();
}

// -----------------------------------------------------------------------------
// Load values from global variables
// -----------------------------------------------------------------------------
void CurveToolPanel::loadValues() const
{
	choice_shape_->SetSelection(curve_circular ? 1 : 0);
	check_flip_->SetValue(curve_flip);
	split_count_->SetValue(curve_split_count);
	text_distance_->SetValue(wxNumberFormatter::ToString(curve_distance, 1, wxNumberFormatter::Style_NoTrailingZeroes));
	text_angle_->SetValue(wxNumberFormatter::ToString(curve_angle, 2, wxNumberFormatter::Style_NoTrailingZeroes));
}

// -----------------------------------------------------------------------------
// Store values to global variables
// -----------------------------------------------------------------------------
void CurveToolPanel::storeValues() const
{
	curve_circular    = static_cast<bool>(choice_shape_->GetSelection());
	curve_flip        = check_flip_->GetValue();
	curve_split_count = split_count_->GetValue();
	wxNumberFormatter::FromString(text_distance_->GetValue(), &curve_distance.value);
	wxNumberFormatter::FromString(text_angle_->GetValue(), &curve_angle.value);
}

// -----------------------------------------------------------------------------
// Show only those options that are relevant
// -----------------------------------------------------------------------------
void CurveToolPanel::showOptions(bool is_circular)
{
	sizer_main_->Detach(panel_distance_);
	panel_distance_->Show(false);

	if (!is_circular)
	{
		sizer_main_->Add(panel_distance_, ui::LayoutHelper(this).sfWithLargeBorder(0, wxRIGHT).Expand());
		panel_distance_->Show(true);
	}

	Layout();
}
