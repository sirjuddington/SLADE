#pragma once

#include "MapEditor/Tools/ToolOverlay.h"

namespace slade::mapeditor
{
class LineDraw;
class MapEditContext;
} // namespace slade::mapeditor

namespace slade::gl::draw2d
{
class LineDrawOverlay : public ToolOverlay
{
public:
	LineDrawOverlay(mapeditor::MapEditContext& context, mapeditor::LineDraw& line_draw);
	~LineDrawOverlay() override = default;

	void drawOverlay(Context& dc) const override;

private:
	mapeditor::MapEditContext* context_;
	mapeditor::LineDraw*       line_draw_;

	void drawLineLength(Context& dc, const Vec2d& p1, const Vec2d& p2) const;
};
} // namespace slade::gl::draw2d
