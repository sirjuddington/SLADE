#pragma once

#include "MapEditor/Tools/ToolOverlay.h"

namespace slade::mapeditor
{
class ObjectEditController;
}
namespace slade::gl
{
class LineBuffer;
}

namespace slade::gl::draw2d
{
class ObjectEditOverlay : public ToolOverlay
{
public:
	ObjectEditOverlay(mapeditor::ObjectEditController& controller);
	~ObjectEditOverlay() override = default;

	void drawOverlay(Context& dc) const override;

private:
	mapeditor::ObjectEditController* controller_ = nullptr;
	unique_ptr<LineBuffer>           lb_box_;
};
} // namespace slade::gl::draw2d
