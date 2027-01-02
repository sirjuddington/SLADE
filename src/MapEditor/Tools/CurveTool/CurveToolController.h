#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade
{
namespace gl::draw2d
{
	class CurveToolOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
	class CurveTool;

	class CurveToolController : public ToolController
	{
	public:
		explicit CurveToolController(MapEditContext& context);
		~CurveToolController() override;

		string toolName() const override { return "Curve Tool"; }
		string toolID() const override { return "curve"; }

		string keybindID() const override { return "me2d_curve_tool"; }
		string actionID() const override { return "mapw_curve_tool"; }

		CurveTool* curveTool() const { return curve_tool_.get(); }

		bool showSelection() override { return false; }

		bool canActivate() override;
		void activate() override;
		void deactivate() override;

		gl::draw2d::ToolOverlay* overlay() const override;

		bool      hasToolPanel() const override { return true; }
		wxWindow* createToolPanel(wxWindow* parent) override;

		bool populateFeatureHelp(vector<string>& help_lines) override;

		void apply() override;

		bool onKeyBindPress(string_view name) override;

	private:
		unique_ptr<CurveTool>                    curve_tool_;
		unique_ptr<gl::draw2d::CurveToolOverlay> view_;
	};
} // namespace mapeditor
} // namespace slade
