#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade::gl::draw2d
{
class ObjectEditOverlay;
}

namespace slade::mapeditor
{
class ObjectEdit;

class ObjectEditController : public ToolController
{
public:
	enum class State
	{
		None,
		Move,
		Left,
		Right,
		Top,
		Bottom,
		TopLeft,
		BottomLeft,
		TopRight,
		BottomRight,
	};

	ObjectEditController(MapEditContext& context);
	~ObjectEditController() override;

	string toolName() const override { return "Object Edit"; }
	string toolID() const override { return "object_edit"; }

	string keybindID() const override { return "me2d_begin_object_edit"; }
	string actionID() const override { return "mapw_edit_objects"; }

	ObjectEdit& objectEdit() const { return *object_edit_; }
	State       state() const { return state_; }
	bool        rotating() const { return rotating_; }

	bool showSelection() override { return false; }

	bool canActivate() override;
	void activate() override;
	void deactivate() override;

	gl::draw2d::ToolOverlay* overlay() const override;

	bool      hasToolPanel() const override { return true; }
	wxWindow* createToolPanel(wxWindow* parent) override;

	bool populateFeatureHelp(vector<string>& help_lines) override;

	void apply() override;

	bool mouseMove(int new_x, int new_y) override;
	bool mouseUp(Input::MouseButton button) override;
	bool onKeyBindPress(string_view name) override;

private:
	unique_ptr<ObjectEdit>                    object_edit_;
	unique_ptr<gl::draw2d::ObjectEditOverlay> overlay_;

	// State
	State state_    = State::None;
	bool  rotating_ = false;

	void determineState();

	bool stateLeft(bool move) const
	{
		return state_ == State::Left
			   || state_ == State::TopLeft
			   || state_ == State::BottomLeft
			   || (move && state_ == State::Move);
	}

	bool stateTop(bool move) const
	{
		return state_ == State::Top
			   || state_ == State::TopLeft
			   || state_ == State::TopRight
			   || (move && state_ == State::Move);
	}

	bool stateRight(bool move) const
	{
		return state_ == State::Right
			   || state_ == State::TopRight
			   || state_ == State::BottomRight
			   || (move && state_ == State::Move);
	}

	bool stateBottom(bool move) const
	{
		return state_ == State::Bottom
			   || state_ == State::BottomRight
			   || state_ == State::BottomLeft
			   || (move && state_ == State::Move);
	}
};
} // namespace slade::mapeditor
