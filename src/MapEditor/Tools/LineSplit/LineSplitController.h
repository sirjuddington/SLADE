#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade
{
namespace gl::draw2d
{
	class LineSplitOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
	class MapEditContext;
	class LineSplit;

	class LineSplitController : public ToolController
	{
	public:
		explicit LineSplitController(MapEditContext& context);
		~LineSplitController() override;

		string toolName() const override { return "Line Splitting"; }
		string toolID() const override { return "line_split"; }

		string keybindID() const override { return "me2d_split_lines"; }
		string actionID() const override { return "mapw_split_lines"; }

		LineSplit* lineSplit() const { return line_split_.get(); }

		bool canActivate() override;
		void activate() override;
		void deactivate() override;

		gl::draw2d::ToolOverlay* overlay() const override;

		bool populateFeatureHelp(vector<string>& help_lines) override;

		void apply() override;

		bool onKeyBindPress(string_view name) override;

	private:
		unique_ptr<LineSplit>                    line_split_;
		unique_ptr<gl::draw2d::LineSplitOverlay> overlay_;
	};
} // namespace mapeditor
} // namespace slade
