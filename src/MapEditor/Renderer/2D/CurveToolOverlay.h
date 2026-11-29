#pragma once

#include "ToolOverlay.h"

namespace slade
{

	namespace mapeditor {
		class MapEditContext;
	} // namespace mapeditor
namespace gl
{
	namespace draw2d
	{
		struct Context;

		class CurveToolOverlay: public ToolOverlay
		{
		public:
			CurveToolOverlay(mapeditor::MapEditContext &context);
			~CurveToolOverlay();
			
			void drawOverlay(Context& dc) const override;
		private:
			slade::mapeditor::MapEditContext *context_;
		};
	} // namespace draw2d
} // namespace gl
} // namespace slade
