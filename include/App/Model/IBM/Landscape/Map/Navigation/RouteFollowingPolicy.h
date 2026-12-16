#ifndef ROUTE_FOLLOWING_POLICY_H_
#define ROUTE_FOLLOWING_POLICY_H_

#include <cstddef>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class NavigationCell;
class NavigationEnvironment;
class PreciseDouble;
struct NavigationRoute;

/** @addtogroup weaver_navigation
 * @{ */

/** @brief Result of one attempt to advance along a route. */
struct RouteFollowingResult
{
	/** @brief Proposed continuous position after advancing. */
	PointContinuous position;
	/** @brief Cell associated with the proposed position. */
	NavigationCell* terrainCell;
	/** @brief Index of the next route cell to follow. */
	size_t nextCellIndex;
	/** @brief Whether the animal reached its destination. */
	bool atDestination;
	/** @brief Whether a route obstruction prevented advancement. */
	bool routeBlocked;
};

/** @brief Advances an animal along a route according to a movement policy. */
class RouteFollowingPolicy
{
public:
	/** @brief Allows deletion through the policy interface. */
	virtual ~RouteFollowingPolicy() = default;
	/** @brief Computes one movement step along a route.
	 * @param route Route to follow.
	 * @param nextCellIndex Index of the next route cell to follow.
	 * @param map Environment used for cell lookup and traversability checks.
	 * @param currentPosition Animal's current continuous position.
	 * @param destination Final continuous destination.
	 * @param remainingDistance Movement distance available for this step.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return Proposed movement position and cell, updated route progress, and status flags.
	 */
	virtual RouteFollowingResult advance(const NavigationRoute& route, size_t nextCellIndex, const NavigationEnvironment& map, const PointContinuous& currentPosition, const PointContinuous& destination, const PreciseDouble& remainingDistance, const PreciseDouble& animalBodySection) const = 0;
};

/** @brief Follows a route by advancing through its continuous waypoints. */
class WaypointRouteFollowingPolicy final : public RouteFollowingPolicy
{
public:
	/** @brief Advances toward the next usable waypoint within the distance budget.
	 * @param route Route to follow.
	 * @param nextCellIndex Index of the next route cell to follow.
	 * @param map Environment used for cell lookup and traversability checks.
	 * @param currentPosition Animal's current continuous position.
	 * @param destination Final continuous destination.
	 * @param remainingDistance Movement distance available for this step.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return Proposed movement position and cell, updated route progress, and status flags.
	 */
	RouteFollowingResult advance(const NavigationRoute& route, size_t nextCellIndex, const NavigationEnvironment& map, const PointContinuous& currentPosition, const PointContinuous& destination, const PreciseDouble& remainingDistance, const PreciseDouble& animalBodySection) const override;
};

/** @} */

#endif
