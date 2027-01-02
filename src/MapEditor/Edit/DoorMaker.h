#pragma once

namespace slade
{

class MapSector;
class MapSide;
class SLADEMap;

namespace mapeditor
{
	class MapEditContext;

	class DoorMaker
	{
	public:
		explicit DoorMaker(MapEditContext& context, const std::vector<MapSector*>& sectors);

		bool haveSpecials() const;
		bool haveNeedleLines() const;

		void makeDoors(SLADEMap& map);

	private:
		void makeDoor(SLADEMap& map, MapSector* sector);

		void resetTextureOffsets(SLADEMap& map, MapSide* side);

		MapEditContext*         context_;
		std::vector<MapSector*> sectors_;
	};
} // namespace mapeditor
} // namespace slade
