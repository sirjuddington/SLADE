#pragma once

namespace slade
{
class MapSector;

namespace mapeditor
{
	class MapEditContext;

	struct DoorMakerConfig {
		std::string texture_door;
		std::string texture_frame;
		std::string texture_ceiling;
		std::string texture_floor;

		bool reset_texture_offsets;
		bool apply_actions;
		bool apply_tag;
	};

	class DoorMaker
	{
	public:
		explicit DoorMaker(MapEditContext& context, const std::vector<MapSector*>& sectors);

		bool haveSpecials() const;
		bool haveNeedleLines() const;

		void makeDoors(const DoorMakerConfig& door_config);
	private:
		MapEditContext*         context_;
		std::vector<MapSector*> sectors_;
	};
} // namespace mapeditor
} // namespace slade
