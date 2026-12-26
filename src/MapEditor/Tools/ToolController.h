#pragma once

#include "MapEditor/Edit/Input.h"

namespace slade
{
namespace gl::draw2d
{
	class ToolOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
	class ToolController
	{
	public:
		virtual ~ToolController();

		virtual std::string toolName() const = 0;
		virtual std::string toolID() const   = 0;

		virtual bool canActivate();
		virtual void activate();
		virtual void deactivate();

		virtual gl::draw2d::ToolOverlay* overlay() const;
		virtual wxWindow*                toolPanel(wxWindow* parent);

		virtual void populateFeatureHelp(std::vector<string>& help_lines);

		virtual void apply();
		virtual void cancel();

		virtual bool mouseMove(int new_x, int new_y);
		virtual bool mouseDown(Input::MouseButton button, int x, int y, bool double_click = false);
		virtual bool mouseUp(Input::MouseButton button);
		virtual bool onKeyBindPress(string_view name);
		virtual bool onKeyBindRelease(string_view name);

		// Signals
		sigslot::signal<> config_changed;
	};
} // namespace mapeditor
} // namespace slade
