#pragma once

namespace slade::gl::draw2d
{
struct Context;

class ToolOverlay
{
public:
	virtual ~ToolOverlay() = default;

	virtual void drawOverlay(Context& dc) const = 0;
};
} // namespace slade::gl::draw2d
