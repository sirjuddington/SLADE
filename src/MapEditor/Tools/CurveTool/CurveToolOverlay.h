#pragma once

#include "MapEditor/Tools/ToolOverlay.h"

namespace slade
{

namespace mapeditor
{
	class CurveToolController;
} // namespace mapeditor
namespace gl::draw2d
{
	class CurveToolOverlay : public ToolOverlay
	{
	public:
		explicit CurveToolOverlay(mapeditor::CurveToolController& controller);
		~CurveToolOverlay() override;

		void drawOverlay(Context& dc) const override;

	private:
		mapeditor::CurveToolController* controller_;
	};
} // namespace gl::draw2d
} // namespace slade
