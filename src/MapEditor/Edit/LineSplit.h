#pragma once

namespace slade::mapeditor
{
class MapEditContext;

class LineSplit
{
public:
	typedef std::vector<Vec2f> PointList;

	explicit LineSplit(MapEditContext& context) : context_(&context) {}

	void begin();
	void end(bool apply = true);

	void changeSplits(int amount);

	const std::vector<PointList>& intermediatePoints() const { return intermediate_points_; }

private:
	MapEditContext* context_;

	// lines to process
	std::vector<MapLine*> lines_;

	// The list of intermediate points per line
	std::vector<PointList> intermediate_points_;

	void calculateIntermediatePoints();
};
} // namespace slade::mapeditor
