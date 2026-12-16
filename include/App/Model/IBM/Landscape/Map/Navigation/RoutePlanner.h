#ifndef ROUTE_PLANNER_H_
#define ROUTE_PLANNER_H_

#include <cstddef>
#include <vector>

#include "App/Model/IBM/Landscape/Map/Navigation/NavigationRoute.h"
#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "Misc/Maths/PreciseDouble.h"

class AnimalNonStatistical;
class RouteCostPolicy;
class RouteDestinationSelectionPolicy;
class NavigationEnvironment;
class NavigationCell;

/** @addtogroup weaver_navigation
 * @{ */

/** @brief Continuous destination candidate and its associated navigation cell. */
struct RouteGoal
{
	/** @brief Cell containing the goal position; must remain valid during planning. */
	const NavigationCell* cell;
	/** @brief Exact continuous goal position. */
	PointContinuous position;
	/** @brief Candidate ordering metadata used by the goal selection policy. */
	size_t priority;
};

/** @brief Route and goal index returned by multi-goal planning. */
struct RoutePlanResult
{
	/** @brief Planned route; an empty route indicates planning failure. */
	NavigationRoute route;
	/** @brief Index of the selected goal, or the goal count if none was selected. */
	size_t goalIndex;
};

/**
 * @brief Plans a route through a navigation environment.
 *
 * Implementations use the supplied route-cost and goal-selection policies so
 * planning algorithms can be replaced independently of animal movement.
 */
class RoutePlanner
{
public:
	/** @brief Allows deletion through the planner interface. */
	virtual ~RoutePlanner() = default;
	/** @brief Plans a route to a specific goal.
	 * @param map Environment in which the route is planned.
	 * @param start Starting cell.
	 * @param goal Goal cell.
	 * @param startPosition Exact starting position.
	 * @param goalPosition Exact goal position.
	 * @param animal Animal for which the route is planned.
	 * @param animalBodySection Animal body section used for traversability.
	 * @param costPolicy Policy for transition costs and remaining-cost estimates.
	 * @return Planned route, or an empty route if no route can be found.
	 */
	virtual NavigationRoute planRoute(const NavigationEnvironment& map, const NavigationCell& start, const NavigationCell& goal, const PointContinuous& startPosition, const PointContinuous& goalPosition, const AnimalNonStatistical& animal, const PreciseDouble& animalBodySection, const RouteCostPolicy& costPolicy) const = 0;
	/** @brief Plans routes to candidate goals and selects one reachable goal.
	 * @param map Environment in which the routes are planned.
	 * @param start Starting cell.
	 * @param startPosition Exact starting position.
	 * @param goals Candidate route goals.
	 * @param animal Animal for which routes are planned.
	 * @param animalBodySection Animal body section used for traversability.
	 * @param costPolicy Policy for transition costs and remaining-cost estimates.
	 * @param selectionPolicy Policy for choosing among reachable goals.
	 * @return Planned route and selected goal index; an empty route and goals.size() indicate failure.
	 */
	virtual RoutePlanResult planRouteToBestGoal(const NavigationEnvironment& map, const NavigationCell& start, const PointContinuous& startPosition, const std::vector<RouteGoal>& goals, const AnimalNonStatistical& animal, const PreciseDouble& animalBodySection, const RouteCostPolicy& costPolicy, const RouteDestinationSelectionPolicy& selectionPolicy) const = 0;
};

/** @brief Route planner that searches the environment with the A* algorithm. */
class AStarRoutePlanner final : public RoutePlanner
{
public:
	/** @brief Plans a route to a specified goal using A*.
	 * @param map Environment in which the route is planned.
	 * @param start Starting cell.
	 * @param goal Goal cell.
	 * @param startPosition Exact starting position.
	 * @param goalPosition Exact goal position.
	 * @param animal Animal for which the route is planned.
	 * @param animalBodySection Animal body section used for traversability.
	 * @param costPolicy Policy for transition costs and remaining-cost estimates.
	 * @return Planned route, or an empty route if no route can be found.
	 */
	NavigationRoute planRoute(const NavigationEnvironment& map, const NavigationCell& start, const NavigationCell& goal, const PointContinuous& startPosition, const PointContinuous& goalPosition, const AnimalNonStatistical& animal, const PreciseDouble& animalBodySection, const RouteCostPolicy& costPolicy) const override;
	/** @brief Plans routes to candidate goals with A* and selects a reachable one.
	 * @param map Environment in which the routes are planned.
	 * @param start Starting cell.
	 * @param startPosition Exact starting position.
	 * @param goals Candidate route goals.
	 * @param animal Animal for which routes are planned.
	 * @param animalBodySection Animal body section used for traversability.
	 * @param costPolicy Policy for transition costs and remaining-cost estimates.
	 * @param selectionPolicy Policy for choosing among reachable goals.
	 * @return Planned route and selected goal index; an empty route and goals.size() indicate failure.
	 */
	RoutePlanResult planRouteToBestGoal(const NavigationEnvironment& map, const NavigationCell& start, const PointContinuous& startPosition, const std::vector<RouteGoal>& goals, const AnimalNonStatistical& animal, const PreciseDouble& animalBodySection, const RouteCostPolicy& costPolicy, const RouteDestinationSelectionPolicy& selectionPolicy) const override;
};

/** @} */

#endif
