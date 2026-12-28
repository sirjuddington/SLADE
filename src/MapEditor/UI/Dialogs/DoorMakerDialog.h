#pragma once

#include "UI/SDialog.h"

namespace slade
{
class MapSector;
class SideTexPanel;
class FlatTexPanel;

namespace mapeditor {
	struct DoorMakerConfig;
};

class DoorMakerDialog : public SDialog
{
public:
	DoorMakerDialog(wxWindow* parent);
	~DoorMakerDialog() override = default;

	mapeditor::DoorMakerConfig configuration() const;
private:
	SideTexPanel *stp_door_    = nullptr;
	SideTexPanel *stp_frame_   = nullptr;
	FlatTexPanel *ftp_floor_   = nullptr;
	FlatTexPanel *ftp_ceiling_ = nullptr;

	wxCheckBox   *cb_reset_offsets_ = nullptr;
	wxCheckBox   *cb_apply_actions_ = nullptr;
	wxCheckBox   *cb_apply_tag_     = nullptr;
};
} // namespace slade
