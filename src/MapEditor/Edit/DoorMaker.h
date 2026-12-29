#pragma once

namespace slade
{

class MapSector;

namespace mapeditor
{
	class MapEditContext;

	class DoorMaker
	{
	public:
		explicit DoorMaker(MapEditContext& context, const std::vector<MapSector*>& sectors);

		bool haveSpecials() const;
		bool haveNeedleLines() const;

		void makeDoors();

	private:
		MapEditContext*         context_;
		std::vector<MapSector*> sectors_;
	};
} // namespace mapeditor
} // namespace slade
