#pragma once

#include "MapEditor/Tools/ToolOverlay.h"

namespace slade
{

namespace mapeditor
{
	class LineSplitController;
} // namespace mapeditor
namespace gl::draw2d
{
	class LineSplitOverlay : public ToolOverlay
	{
	public:
		explicit LineSplitOverlay(mapeditor::LineSplitController& controller);
		void drawOverlay(Context& dc) const override;

	private:
		mapeditor::LineSplitController* controller_;
	};
} // namespace gl::draw2d
} // namespace slade
