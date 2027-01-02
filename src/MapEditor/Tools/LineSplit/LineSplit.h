#pragma once

namespace slade::mapeditor
{
class MapEditContext;

class LineSplit
{
public:
	typedef vector<Vec2f> PointList;

	explicit LineSplit(MapEditContext& context) : context_(&context) {}

	void activate(const vector<MapLine*>& lines);
	void apply() const;
	void deactivate();

	void changeSplits(int amount);

	const vector<PointList>& intermediatePoints() const { return intermediate_points_; }

private:
	MapEditContext* context_;

	// lines to process
	vector<MapLine*> lines_;

	// The list of intermediate points per line
	vector<PointList> intermediate_points_;

	void calculateIntermediatePoints();
};
} // namespace slade::mapeditor
