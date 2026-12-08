#pragma once

#include "ToolController.h"

namespace slade
{
namespace gl::draw2d {
	class CurveToolOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
class MapEditContext;
class LineSplit;

class CurveToolController: public ToolController
{
public:
	explicit CurveToolController(MapEditContext &context);
	~CurveToolController() override;

	std::string toolName() override { return "Curve Tool"; }

	bool canActivate() override;
	void activate() override;
	void deactivate() override;

	gl::draw2d::ToolOverlay* overlay() override;

	void apply() override;
	void cancel() override;
private:
	MapEditContext *context_;

	std::unique_ptr<gl::draw2d::CurveToolOverlay> view_;
};
} // namespace slade::mapeditor
} // namespace slade
