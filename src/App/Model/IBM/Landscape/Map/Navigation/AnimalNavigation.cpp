#include "App/Model/IBM/Landscape/Map/Navigation/AnimalNavigation.h"

#include "App/Model/IBM/Landscape/Map/Navigation/NavigationEnvironment.h"
#include "App/Model/IBM/Landscape/Map/Navigation/DestinationSelectionPolicy.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RouteCostPolicy.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RouteFollowingPolicy.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RoutePlanner.h"

#include <utility>

AnimalNavigation::AnimalNavigation()
	: destinationSelectionPolicy(std::make_shared<RandomizedCandidateSelectionPolicy>()),
	  routeCostPolicy(std::make_shared<EuclideanRouteCostPolicy>()),
	  routeDestinationSelectionPolicy(std::make_shared<CandidatePriorityRouteSelectionPolicy>()),
	  routePlanner(std::make_shared<AStarRoutePlanner>()),
	  routeFollowingPolicy(std::make_shared<WaypointRouteFollowingPolicy>()),
	  nextRouteCellIndex(1u)
{
}

void AnimalNavigation::clearRoute()
{
	navigationRoute.waypoints.clear();
	nextRouteCellIndex = 1u;
}

void AnimalNavigation::setDestinationSelectionPolicy(std::shared_ptr<const DestinationSelectionPolicy> policy)
{
	if (policy)
	{
		destinationSelectionPolicy = std::move(policy);
		clearRoute();
	}
}

void AnimalNavigation::setRouteCostPolicy(std::shared_ptr<const RouteCostPolicy> policy)
{
	if (policy)
	{
		routeCostPolicy = std::move(policy);
		clearRoute();
	}
}

void AnimalNavigation::setRouteDestinationSelectionPolicy(std::shared_ptr<const RouteDestinationSelectionPolicy> policy)
{
	if (policy)
	{
		routeDestinationSelectionPolicy = std::move(policy);
		clearRoute();
	}
}

void AnimalNavigation::setRoutePlanner(std::shared_ptr<const RoutePlanner> planner)
{
	if (planner)
	{
		routePlanner = std::move(planner);
		clearRoute();
	}
}

void AnimalNavigation::setRouteFollowingPolicy(std::shared_ptr<const RouteFollowingPolicy> policy)
{
	if (policy)
	{
		routeFollowingPolicy = std::move(policy);
		clearRoute();
	}
}

std::vector<size_t> AnimalNavigation::rankCandidates(size_t candidateCount, const std::function<bool(size_t, size_t)>& isBetter) const
{
	return destinationSelectionPolicy->rankCandidates(candidateCount, isBetter);
}

size_t AnimalNavigation::planRouteToBestGoal(const NavigationEnvironment& map, const NavigationCell& start, const PointContinuous& position,
	const std::vector<RouteGoal>& goals, const AnimalNonStatistical& animal, const PreciseDouble& bodySection)
{
	RoutePlanResult result = routePlanner->planRouteToBestGoal(
		map, start, position, goals, animal, bodySection, *routeCostPolicy, *routeDestinationSelectionPolicy);
	if (result.route.waypoints.empty() || result.goalIndex >= goals.size())
	{
		clearRoute();
		return goals.size();
	}

	navigationRoute = std::move(result.route);
	// The first waypoint is the animal's current position; following begins
	// at the first waypoint after it.
	nextRouteCellIndex = 1u;
	return result.goalIndex;
}

RouteFollowingResult AnimalNavigation::advance(const NavigationEnvironment& map, NavigationCell& start, const PointContinuous& position,
	const PointContinuous& destination, const AnimalNonStatistical& animal,
	const PreciseDouble& remainingDistance, const PreciseDouble& bodySection)
{
	RouteFollowingResult movement = routeFollowingPolicy->advance(
		navigationRoute, nextRouteCellIndex, map, position, destination, remainingDistance, bodySection);
	if (movement.routeBlocked)
	{
		// The map may have changed since planning. Replan once to the current
		// destination before giving up on movement for this attempt.
		NavigationCell* const goalCell = map.getCell(destination);
		if (goalCell != nullptr)
		{
			navigationRoute = routePlanner->planRoute(map, start, *goalCell, position, destination, animal, bodySection, *routeCostPolicy);
			nextRouteCellIndex = 1u;
			movement = routeFollowingPolicy->advance(
				navigationRoute, nextRouteCellIndex, map, position, destination, remainingDistance, bodySection);
		}

		if (movement.routeBlocked)
		{
			// Leave the animal in its current cell and clear invalid route state.
			clearRoute();
			movement = {position, &start, nextRouteCellIndex, true, false};
		}
	}

	nextRouteCellIndex = movement.nextCellIndex;
	return movement;
}
