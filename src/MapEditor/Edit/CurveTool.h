#pragma once

#include "Geometry/Vectors.h"

namespace slade
{
	class MapLine;
	class MapSector;
	class MapSide;
	class SLADEMap;

	namespace mapeditor {
		class MapEditContext;

		class CurveTool
		{
		public:
			struct Curve {
				MapLine  *line = nullptr;
				std::vector<Vec2d>  curve_points;

				explicit Curve(MapLine *line, const std::vector<Vec2d>& initial_curve = std::vector<Vec2d>()):line(line), curve_points(initial_curve) {}

				MapSide *frontSide() const;
				MapSide *backSide() const;

				MapSector* frontSector() const;
				MapSector* backSector() const;

				Vec2d curveStart() const;
				Vec2d curveEnd() const;

				void calculatePoints();
				void apply(SLADEMap& map);
			};

			explicit CurveTool(MapEditContext& context) : context_(&context) {}

			void begin(const std::vector<MapLine*>& lines);
			void apply();
			void cancel();

			void update();

			void flipDirection();
			void changeSplits(int amount);
			void changeCurveDistance(double amount);

			const std::vector<Curve>& curves() const { return curves_; }
		private:
			void applyCurve(Curve& curve);

			MapEditContext*     context_;
			std::vector<Curve>	curves_;

		};
	} // namespace slade::mapeditor
} // namespace slade
