#pragma once

#include "MapEditor/Tools/ToolController.h"

namespace slade
{
namespace gl::draw2d
{
	class CurveToolOverlay;
} // namespace gl::draw2d

namespace mapeditor
{
	class MapEditContext;
	class LineSplit;

	class CurveToolController : public ToolController
	{
	public:
		explicit CurveToolController(MapEditContext& context);
		~CurveToolController() override;

		std::string toolName() const override { return "Curve Tool"; }
		std::string toolID() const override { return "curve"; }

		bool canActivate() override;
		void activate() override;

		gl::draw2d::ToolOverlay* overlay() const override;
		wxWindow*                toolPanel(wxWindow* parent) override;

		void populateFeatureHelp(std::vector<string>& help_lines) override;

		void apply() override;
		void cancel() override;

		bool onKeyBindPress(string_view name) override;

	private:
		MapEditContext* context_;

		std::unique_ptr<gl::draw2d::CurveToolOverlay> view_;
	};
} // namespace mapeditor
} // namespace slade
