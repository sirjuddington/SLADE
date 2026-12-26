#pragma once

#include "MapEditor/Tools/ToolOverlay.h"

namespace slade
{

namespace mapeditor
{
	class MapEditContext;
} // namespace mapeditor
namespace gl::draw2d
{
	struct Context;

	class LineSplitOverlay : public ToolOverlay
	{
	public:
		explicit LineSplitOverlay(mapeditor::MapEditContext& context);
		void drawOverlay(Context& dc) const override;

	private:
		mapeditor::MapEditContext* context_;
	};
} // namespace gl::draw2d
} // namespace slade
