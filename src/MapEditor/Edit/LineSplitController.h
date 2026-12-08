#pragma once

#include "ToolController.h"

namespace slade
{
namespace gl::draw2d {
	class LineSplitOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
class MapEditContext;
class LineSplit;

class LineSplitController: public ToolController
{
public:
	explicit LineSplitController(MapEditContext &context);
	~LineSplitController() override;

	bool canActivate() override;
	void activate() override;
	void deactivate() override;

	gl::draw2d::ToolOverlay* overlay() override;

	void apply() override;

	bool onKeyBindPress(string_view name) override;
private:
	MapEditContext *context_;

	std::unique_ptr<gl::draw2d::LineSplitOverlay> overlay_;
};
} // namespace slade::mapeditor
} // namespace slade
