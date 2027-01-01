#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade
{
class ObjectEditPanel;
}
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
	ObjectEditController(MapEditContext& context);
	~ObjectEditController() override;

	string toolName() const override { return "Object Edit"; }
	string toolID() const override { return "object_edit"; }

	ObjectEdit& objectEdit() const { return *object_edit_; }

	bool showSelection() override { return false; }

	bool canActivate() override;
	void activate() override;

	gl::draw2d::ToolOverlay* overlay() const override;

	bool      hasToolPanel() const override { return true; }
	wxWindow* createToolPanel(wxWindow* parent) override;
	void      initToolPanel() const override;

	bool populateFeatureHelp(vector<string>& help_lines) override;

	void apply() override;
	void cancel() override;

	bool mouseMove(int new_x, int new_y) override;
	bool mouseUp(Input::MouseButton button) override;
	bool onKeyBindPress(string_view name) override;

private:
	unique_ptr<ObjectEdit>                    object_edit_;
	unique_ptr<gl::draw2d::ObjectEditOverlay> overlay_;
	ObjectEditPanel*                          panel_ = nullptr;
};
} // namespace slade::mapeditor
