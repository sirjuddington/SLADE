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
		ToolController(MapEditContext& context) : context_(&context) {}
		virtual ~ToolController();

		virtual string toolName() const = 0;
		virtual string toolID() const   = 0;

		virtual string keybindID() const { return ""; }
		virtual string actionID() const { return ""; }

		MapEditContext* context() const { return context_; }

		virtual bool showSelection();

		virtual bool canActivate();
		virtual void activate();
		virtual void deactivate();

		virtual gl::draw2d::ToolOverlay* overlay() const;

		virtual bool      hasToolPanel() const;
		virtual wxWindow* createToolPanel(wxWindow* parent);

		virtual bool populateFeatureHelp(vector<string>& help_lines);

		virtual void apply();

		virtual bool mouseMove(int new_x, int new_y);
		virtual bool mouseDown(Input::MouseButton button, int x, int y, bool double_click = false);
		virtual bool mouseUp(Input::MouseButton button);
		virtual bool onKeyBindPress(string_view name);
		virtual bool onKeyBindRelease(string_view name);

		// Signals
		struct Signals
		{
			sigslot::signal<> config_changed;
		};
		Signals&       signals() { return signals_; }
		const Signals& signals() const { return signals_; }

	protected:
		MapEditContext* context_ = nullptr;
		Signals         signals_;
	};
} // namespace mapeditor
} // namespace slade
