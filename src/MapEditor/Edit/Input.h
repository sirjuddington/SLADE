#pragma once

#include "General/KeyBind.h"

#undef None

// Forward delcarations
class wxMouseEvent;
namespace slade::mapeditor
{
class MapEditContext;
class ToolController;
} // namespace slade::mapeditor

namespace slade::mapeditor
{
class Input : public KeyBindHandler
{
public:
	enum class MouseState
	{
		Normal,
		Selection,
		Move,
		ThingAngle,
		Paste,
		TagSectors,
		TagThings,
		MouseLook,
		GenericTool
	};

	enum class DragType
	{
		None,
		Selection,
		Move,
		MouseLook
	};

	enum MouseButton
	{
		Left = 0,
		Middle,
		Right,
		Mouse4,
		Mouse5
	};

	Input(MapEditContext& context);

	bool       panning() const { return panning_; }
	MouseState mouseState() const { return mouse_state_; }
	Vec2i      mousePos() const { return mouse_pos_; }
	Vec2d      mousePosMap() const { return mouse_pos_map_; }
	Vec2i      mouseDownPos() const { return mouse_down_pos_; }
	Vec2d      mouseDownPosMap() const { return mouse_down_pos_map_; }
	bool       shiftDown() const { return shift_down_; }
	bool       ctrlDown() const { return ctrl_down_; }
	bool       altDown() const { return alt_down_; }
	bool       mouseButtonDown(MouseButton button) const { return mouse_button_down_[static_cast<int>(button)]; }

	// Mouse handling
	void setMouseState(MouseState state);
	void setMousePos(const Vec2i& pos);
	bool mouseMove(int new_x, int new_y);
	bool mouseDown(MouseButton button, int x, int y, bool double_click = false);
	bool mouseUp(MouseButton button);
	void mouseWheel(double amount);
	void mouseLeave();
	void blockMouseDrag() { block_mouse_drag_ = true; }

	// Tool handling
	void            setToolController(string_view tool_id);
	void            setToolController(ToolController* delegate);
	ToolController* activeToolController() const { return tool_controller_; }
	void            acceptTool();
	void            cancelTool();

	// Keyboard handling
	void updateKeyModifiers(bool shift, bool ctrl, bool alt)
	{
		shift_down_ = shift;
		ctrl_down_  = ctrl;
		alt_down_   = alt;
	}
	void updateKeyModifiersWx(int modifiers);
	bool keyDown(string_view key) const;
	bool keyUp(string_view key) const;

	// Keybind handling
	void onKeyBindPress(string_view name) override;
	void onKeyBindRelease(string_view name) override;
	void handleKeyBind2dView(string_view name);
	void handleKeyBind2d(string_view name);
	void handleKeyBind3d(string_view name);
	bool updateCamera3d(double mult) const;

	static string mouseButtonKBName(MouseButton button);

private:
	void deactivateToolController();

	MapEditContext* context_ = nullptr;

	// Mouse
	MouseState      mouse_state_          = MouseState::Normal;
	ToolController* tool_controller_      = nullptr;
	bool            mouse_button_down_[5] = { false, false, false, false, false };
	Vec2i           mouse_pos_            = { 0, 0 };
	Vec2d           mouse_pos_map_        = { 0, 0 };
	Vec2i           mouse_down_pos_       = { -1, -1 };
	Vec2d           mouse_down_pos_map_   = { -1, -1 };
	DragType        mouse_drag_           = DragType::None;
	double          mouse_wheel_accum_    = 0;
	bool            panning_              = false;
	bool            block_mouse_drag_     = false;

	// Keyboard
	bool shift_down_ = false;
	bool ctrl_down_  = false;
	bool alt_down_   = false;
};
} // namespace slade::mapeditor
