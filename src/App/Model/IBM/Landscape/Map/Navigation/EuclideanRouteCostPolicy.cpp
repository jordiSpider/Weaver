#include "App/Model/IBM/Landscape/Map/Navigation/RouteCostPolicy.h"

#include "App/Model/IBM/Landscape/Map/Geometry/Geometry.h"
#include "App/Model/IBM/Landscape/Map/Navigation/NavigationCell.h"

using namespace std;

PreciseDouble EuclideanRouteCostPolicy::calculateTransitionCost(const NavigationCell& from, const NavigationCell& to, const AnimalNonStatistical&) const
{
	return Geometry::calculateDistanceBetweenPoints(from.getCenter(), to.getCenter());
}

PreciseDouble EuclideanRouteCostPolicy::estimateRemainingCost(const NavigationCell& from, const NavigationCell& goal, const AnimalNonStatistical&) const
{
	return Geometry::calculateDistanceBetweenPoints(from.getCenter(), goal.getCenter());
}

PreciseDouble RouteCostPolicy::calculateTransitionCost(const PointContinuous&, const NavigationCell& from, const PointContinuous&, const NavigationCell& to, const AnimalNonStatistical& animal) const
{
	// Preserve compatibility for policies that implement only cell-based
	// costs; position-aware policies can override this overload.
	return calculateTransitionCost(from, to, animal);
}

PreciseDouble RouteCostPolicy::estimateRemainingCost(const PointContinuous&, const NavigationCell& from, const PointContinuous&, const NavigationCell& goal, const AnimalNonStatistical& animal) const
{
	// Preserve compatibility for policies that implement only cell-based
	// estimates; position-aware policies can override this overload.
	return estimateRemainingCost(from, goal, animal);
}

PreciseDouble EuclideanRouteCostPolicy::calculateTransitionCost(const PointContinuous& fromPosition, const NavigationCell&, const PointContinuous& toPosition, const NavigationCell&, const AnimalNonStatistical&) const
{
	return Geometry::calculateDistanceBetweenPoints(fromPosition, toPosition);
}

PreciseDouble EuclideanRouteCostPolicy::estimateRemainingCost(const PointContinuous& fromPosition, const NavigationCell&, const PointContinuous& goalPosition, const NavigationCell&, const AnimalNonStatistical&) const
{
	return Geometry::calculateDistanceBetweenPoints(fromPosition, goalPosition);
}
