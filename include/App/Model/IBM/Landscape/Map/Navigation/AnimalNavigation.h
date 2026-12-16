#ifndef ANIMAL_NAVIGATION_H_
#define ANIMAL_NAVIGATION_H_

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include "App/Model/IBM/Landscape/Map/Navigation/NavigationRoute.h"

class AnimalNonStatistical;
class DestinationSelectionPolicy;
class NavigationEnvironment;
class PreciseDouble;
class RouteCostPolicy;
class RouteDestinationSelectionPolicy;
class RouteFollowingPolicy;
class RoutePlanner;
class NavigationCell;
struct RouteFollowingResult;
struct RouteGoal;

/**
 * @brief Coordinates an animal's destination and route navigation policies.
 * @ingroup weaver_navigation
 *
 * Owns the active policies and route progress for one animal. Replacing a
 * policy clears the current route so that it is replanned with the new policy.
 */
class AnimalNavigation
{
public:
	/** @brief Creates navigation with the default destination, planning, cost, and following policies. */
	AnimalNavigation();

	/** @brief Replaces the policy used to rank ecological destination candidates.
	 * @param policy Policy to install. A null pointer is ignored.
	 */
	void setDestinationSelectionPolicy(std::shared_ptr<const DestinationSelectionPolicy> policy);
	/** @brief Replaces the route cost and heuristic policy.
	 * @param policy Policy to install. A null pointer is ignored.
	 */
	void setRouteCostPolicy(std::shared_ptr<const RouteCostPolicy> policy);
	/** @brief Replaces the policy used to choose among reachable route goals.
	 * @param policy Policy to install. A null pointer is ignored.
	 */
	void setRouteDestinationSelectionPolicy(std::shared_ptr<const RouteDestinationSelectionPolicy> policy);
	/** @brief Replaces the route planning algorithm.
	 * @param planner Planner to install. A null pointer is ignored.
	 */
	void setRoutePlanner(std::shared_ptr<const RoutePlanner> planner);
	/** @brief Replaces the policy used to advance along a planned route.
	 * @param policy Policy to install. A null pointer is ignored.
	 */
	void setRouteFollowingPolicy(std::shared_ptr<const RouteFollowingPolicy> policy);

	/** @brief Ranks destination candidates using the configured destination policy.
	 * @param candidateCount Number of candidates to rank.
	 * @param isBetter Comparator that returns true when its first index is preferred.
	 * @return Candidate indices in selection order.
	 */
	std::vector<size_t> rankCandidates(size_t candidateCount, const std::function<bool(size_t, size_t)>& isBetter) const;
	/** @brief Plans a route and chooses the best reachable goal.
	 * @param map Environment in which routes are planned.
	 * @param start Cell containing the animal's current position.
	 * @param position Animal's current continuous position.
	 * @param goals Candidate route goals.
	 * @param animal Animal used by cost policies to evaluate transitions.
	 * @param bodySection Animal body section used for traversability checks.
	 * @return Index of the selected goal, or goals.size() if no goal is reachable.
	 */
	size_t planRouteToBestGoal(const NavigationEnvironment& map, const NavigationCell& start, const PointContinuous& position,
		const std::vector<RouteGoal>& goals, const AnimalNonStatistical& animal, const PreciseDouble& bodySection);
	/** @brief Advances along the current route and replans if it becomes blocked.
	 * @param map Environment used to check and plan movement.
	 * @param start Cell containing the animal's current position.
	 * @param position Animal's current continuous position.
	 * @param destination Current route destination.
	 * @param animal Animal used by the route cost policy.
	 * @param remainingDistance Movement distance available for this step.
	 * @param bodySection Animal body section used for traversability checks.
	 * @return Proposed movement position, cell, route progress, and destination/block status.
	 */
	RouteFollowingResult advance(const NavigationEnvironment& map, NavigationCell& start, const PointContinuous& position,
		const PointContinuous& destination, const AnimalNonStatistical& animal,
		const PreciseDouble& remainingDistance, const PreciseDouble& bodySection);
	/** @brief Discards the current route and resets route progress. */
	void clearRoute();

private:
	std::shared_ptr<const DestinationSelectionPolicy> destinationSelectionPolicy;
	std::shared_ptr<const RouteCostPolicy> routeCostPolicy;
	std::shared_ptr<const RouteDestinationSelectionPolicy> routeDestinationSelectionPolicy;
	std::shared_ptr<const RoutePlanner> routePlanner;
	std::shared_ptr<const RouteFollowingPolicy> routeFollowingPolicy;
	NavigationRoute navigationRoute;
	size_t nextRouteCellIndex;
};

#endif
