#pragma once

#include "Archive/MapDesc.h"
#include "General/SActionHandler.h"

// Forward declarations
namespace slade
{
class InfoOverlay3D;
class LineInfoOverlay;
class MapCanvas;
class MCOverlay;
class SectorInfoOverlay;
class ThingInfoOverlay;
class UndoManager;
class UndoStep;
class VertexInfoOverlay;
namespace gl
{
	class Camera;
	namespace draw2d
	{
		struct Context;
	}
} // namespace gl
namespace ui
{
	enum class MouseCursor;
}
namespace map
{
	class MapSpecials;
}
namespace mapeditor
{
	class ToolController;
	class ObjectEditController;
	class LoadingOverlay;
	class Edit2D;
	class Edit3D;
	class Input;
	class ItemSelection;
	class LineDraw;
	class LineSplit;
	class LineSplitController;
	class CurveTool;
	class CurveToolController;
	class MoveObjects;
	class ObjectEdit;
	class Renderer;
	enum class Mode;
	enum class SectorMode;
	struct Item;
} // namespace mapeditor
} // namespace slade

namespace slade::mapeditor
{
class MapEditContext : public SActionHandler
{
public:
	struct EditorMessage
	{
		string message;
		long   act_time;

		EditorMessage(string_view message, long act_time) : message{ message }, act_time{ act_time } {}
	};

	MapEditContext();
	~MapEditContext() override;

	SLADEMap&           map() const { return *map_; }
	Mode                editMode() const { return edit_mode_; }
	SectorMode          sectorEditMode() const { return sector_mode_; }
	double              gridSize() const;
	ItemSelection&      selection() const { return *selection_; }
	Item                hilightItem() const;
	vector<MapSector*>& taggedSectors() { return tagged_sectors_; }
	vector<MapLine*>&   taggedLines() { return tagged_lines_; }
	vector<MapThing*>&  taggedThings() { return tagged_things_; }
	vector<MapLine*>&   taggingLines() { return tagging_lines_; }
	vector<MapThing*>&  taggingThings() { return tagging_things_; }
	vector<MapThing*>&  pathedThings() { return pathed_things_; }
	bool                gridSnap() const { return grid_snap_; }
	UndoManager*        undoManager() const { return undo_manager_.get(); }
	MapDesc&            mapDesc() { return map_desc_; }
	MapCanvas*          canvas() const { return canvas_; }
	Renderer&           renderer() const { return *renderer_; }
	Input&              input() const { return *input_; }
	bool                mouseLocked() const { return mouse_locked_; }

	void setEditMode(Mode mode);
	void setPrevEditMode() { setEditMode(edit_mode_prev_); }
	void setSectorEditMode(SectorMode mode);
	void cycleSectorEditMode();
	void setCanvas(MapCanvas* canvas) { canvas_ = canvas; }
	void lockMouse(bool lock);
	void move3dCameraToCursor() const;

	// General
	void update(double frametime);

	// Map loading
	bool openMap(const MapDesc& map);
	void clearMap();

	// Selection/hilight
	void showItem(int index) const;
	void updateTagged();
	void selectionUpdated();
	void clearSelection() const;

	// Grid
	void   incrementGrid();
	void   decrementGrid();
	double snapToGrid(double position, bool force = true) const;
	Vec2d  relativeSnapToGrid(const Vec2d& origin, const Vec2d& mouse_pos) const;

	// Tag edit
	int  beginTagEdit();
	void tagSectorAt(const Vec2d& pos);
	void endTagEdit(bool accept = true);

	// Editing handlers
	MoveObjects& moveObjects() const { return *move_objects_; }
	Edit3D&      edit3D() const { return *edit_3d_; }
	Edit2D&      edit2D() const { return *edit_2d_; }

	// Controllers
	ToolController& lineSplitController() const { return *line_split_controller_; }
	ToolController& curveToolController() const { return *curve_tool_controller_; }
	ToolController& objectEditController() const { return *object_edit_controller_; }
	ToolController& lineDrawController() const { return *line_draw_controller_; }
	ToolController& shapeDrawController() const { return *shape_draw_controller_; }

	// Editor messages
	unsigned      numEditorMessages() const { return editor_messages_.size(); }
	const string& editorMessage(int index);
	long          editorMessageTime(int index) const;
	void          addEditorMessage(string_view message);

	// Feature help text
	const vector<string>& featureHelpLines() const { return feature_help_lines_; }
	void                  setFeatureHelp(const vector<string>& lines);

	// Undo/Redo
	void beginUndoRecord(string_view name, bool mod = true, bool create = true, bool del = true);
	void beginUndoRecordLocked(string_view name, bool mod = true, bool create = true, bool del = true);
	bool endUndoRecord(bool success = true);
	void recordPropertyChangeUndoStep(MapObject* object) const;
	void doUndo();
	void doRedo();
	void resetLastUndoLevel() { last_undo_level_ = ""; }

	// Overlays
	MCOverlay* currentOverlay() const { return overlay_current_.get(); }
	bool       overlayActive() const;
	void       closeCurrentOverlay(bool cancel = false) const;
	void       openSectorTextureOverlay(const vector<MapSector*>& sectors);
	void       openQuickTextureOverlay();
	void       openLineTextureOverlay();
	bool       infoOverlayActive() const { return info_showing_; }
	void       updateInfoOverlay() const;
	void       updateInfoOverlay3d();
	void       drawInfoOverlay(gl::draw2d::Context& dc, float alpha) const;

	// Loading overlay
	bool            loadingOverlayActive() const;
	LoadingOverlay& loadingOverlay();
	void            closeLoadingOverlay() const;

	// Player start swapping
	void swapPlayerStart3d();
	void swapPlayerStart2d(const Vec2d& pos);
	void resetPlayerStart() const;

	// Renderer
	gl::Camera& camera3d() const;
	void        set3DThingVisibility(int visibility);
	void        set3DThingBoxes(int visibility);
	void        toggle3DFog();
	void        toggle3DFullbright();
	bool        throttleFramerate() const;

	// Misc
	string modeString(bool plural = true) const;
	bool   handleKeyBind(string_view key, Vec2d position);
	void   updateDisplay() const;
	void   updateStatusText() const;
	void   updateToolbar() const;
	void   updateThingLists();
	void   setCursor(ui::MouseCursor cursor) const;
	void   forceRefreshRenderer(bool r2d, bool r3d) const;
	bool   populateContextMenu(wxMenu& menu) const;


protected:
	// SAction handler
	bool handleAction(string_view id) override;

private:
	unique_ptr<SLADEMap> map_;
	MapCanvas*           canvas_ = nullptr;
	MapDesc              map_desc_;
	long                 next_frame_length_ = 0;

	// Undo/Redo stuff
	unique_ptr<UndoManager> undo_manager_;
	unique_ptr<UndoStep>    us_create_delete_;
	UndoManager*            undo_record_manager_ = nullptr; // Manager that began the current undo record

	// Editor state
	Mode                      edit_mode_;
	Mode                      edit_mode_prev_;
	unique_ptr<ItemSelection> selection_;
	int                       grid_size_ = 9;
	SectorMode                sector_mode_;
	bool                      grid_snap_    = true;
	int                       current_tag_  = 0;
	bool                      mouse_locked_ = false;

	// Undo/Redo
	bool   undo_modified_ = false;
	bool   undo_created_  = false;
	bool   undo_deleted_  = false;
	string last_undo_level_;

	// Tagged items
	vector<MapSector*> tagged_sectors_;
	vector<MapLine*>   tagged_lines_;
	vector<MapThing*>  tagged_things_;

	// Tagging items
	vector<MapLine*>  tagging_lines_;
	vector<MapThing*> tagging_things_;

	// Pathed things
	vector<MapThing*> pathed_things_;

	// Editing
	unique_ptr<MoveObjects> move_objects_;
	unique_ptr<Edit2D>      edit_2d_;
	unique_ptr<Edit3D>      edit_3d_;

	// Tool Controllers
	unique_ptr<ToolController> line_split_controller_;
	unique_ptr<ToolController> curve_tool_controller_;
	unique_ptr<ToolController> object_edit_controller_;
	unique_ptr<ToolController> line_draw_controller_;
	unique_ptr<ToolController> shape_draw_controller_;

	// Object properties and copy/paste
	unique_ptr<MapThing>  copy_thing_;
	unique_ptr<MapSector> copy_sector_;
	unique_ptr<MapSide>   copy_side_front_;
	unique_ptr<MapSide>   copy_side_back_;
	unique_ptr<MapLine>   copy_line_;

	// Editor messages
	vector<EditorMessage> editor_messages_;

	// Feature help text
	vector<string> feature_help_lines_;

	// Player start swap
	Vec2d player_start_pos_;
	int   player_start_dir_ = 0;

	// Renderer
	unique_ptr<Renderer> renderer_;
	bool                 camera_moving_ = false;
	int                  camera_angle_  = -1;

	// Input
	unique_ptr<Input> input_;

	// Full-Screen Overlay
	unique_ptr<MCOverlay>      overlay_current_;
	unique_ptr<LoadingOverlay> loading_overlay_;

	// Info overlays
	bool                          info_showing_ = false;
	unique_ptr<VertexInfoOverlay> info_vertex_;
	unique_ptr<LineInfoOverlay>   info_line_;
	unique_ptr<SectorInfoOverlay> info_sector_;
	unique_ptr<ThingInfoOverlay>  info_thing_;
	unique_ptr<InfoOverlay3D>     info_3d_;
};
} // namespace slade::mapeditor
