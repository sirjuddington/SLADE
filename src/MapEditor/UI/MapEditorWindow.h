#pragma once

#include "General/SActionHandler.h"
#include "UI/STopWindow.h"

namespace slade::ui
{
class SAuiManager;
}

namespace slade
{
class MapCanvas;
class MapChecksPanel;
class MapObjectPropsPanel;
class ObjectEditPanel;
class ScriptEditorPanel;
class UndoManager;
class UndoManagerHistoryPanel;
struct MapDesc;

namespace mapeditor
{
	class ObjectEditGroup;
	class ToolController;
} // namespace mapeditor

class MapEditorWindow : public STopWindow, public SActionHandler
{
public:
	MapEditorWindow();
	~MapEditorWindow() override;

	void setupMenu();
	void setupLayout();
	bool chooseMap(Archive* archive = nullptr);
	bool openMap(const MapDesc& map);
	void loadMapScripts(const MapDesc& map);
	bool writeMap(Archive& wad, const string& name = "MAP01", bool nodes = true);
	bool saveMap();
	bool saveMapAs();
	void closeMap() const;
	void forceRefresh(bool renderer = false) const;
	void setUndoManager(UndoManager* manager) const;
	bool tryClose();
	bool hasMapOpen(const Archive* archive) const;
	void reloadScriptsMenu() const;

	MapObjectPropsPanel* propsPanel() const { return panel_obj_props_; }
	ObjectEditPanel*     objectEditPanel() const { return panel_obj_edit_; }

	void showObjectEditPanel(bool show, mapeditor::ObjectEditGroup* group);
	void showShapeDrawPanel(bool show = true);

	void showToolPanel(const mapeditor::ToolController* tool, bool show = true);

	// SAction handler
	bool handleAction(string_view id) override;

private:
	MapCanvas*                       map_canvas_          = nullptr;
	MapObjectPropsPanel*             panel_obj_props_     = nullptr;
	ScriptEditorPanel*               panel_script_editor_ = nullptr;
	vector<unique_ptr<ArchiveEntry>> map_data_;
	ObjectEditPanel*                 panel_obj_edit_     = nullptr;
	MapChecksPanel*                  panel_checks_       = nullptr;
	UndoManagerHistoryPanel*         panel_undo_history_ = nullptr;
	wxMenu*                          menu_scripts_       = nullptr;
	wxChoice*                        view_distance_      = nullptr;
	ui::SAuiManager*                 aui_mgr_            = nullptr;

	void buildNodes(Archive* wad);
	void lockMapEntries(bool lock = true) const;

	// Events
	void onClose(wxCloseEvent& e);
	void onSize(wxSizeEvent& e);

	// Tool panes
	wxString toolPaneName(const mapeditor::ToolController* tool);
	void     setupToolPane(mapeditor::ToolController* tool);
};
} // namespace slade
