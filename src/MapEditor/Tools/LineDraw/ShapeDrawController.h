#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade::gl::draw2d
{
class LineDrawOverlay;
}

namespace slade::mapeditor
{
class LineDraw;
class ShapeDrawController : public ToolController
{
public:
	ShapeDrawController(MapEditContext& context);
	~ShapeDrawController() override;

	string toolName() const override { return "Shape Drawing"; }
	string toolID() const override { return "shape_draw"; }

	string keybindID() const override { return "me2d_begin_shapedraw"; }
	string actionID() const override { return "mapw_draw_shape"; }

	LineDraw& lineDraw() const { return *line_draw_; }

	bool canActivate() override;
	void activate() override;
	void deactivate() override;

	gl::draw2d::ToolOverlay* overlay() const override;

	bool      hasToolPanel() const override { return true; }
	wxWindow* createToolPanel(wxWindow* parent) override;

	bool populateFeatureHelp(vector<string>& help_lines) override;

	void apply() override;

	bool mouseMove(int new_x, int new_y) override;
	bool mouseDown(Input::MouseButton button, int x, int y, bool double_click = false) override;

private:
	unique_ptr<LineDraw>                    line_draw_;
	unique_ptr<gl::draw2d::LineDrawOverlay> overlay_;
};
} // namespace slade::mapeditor
