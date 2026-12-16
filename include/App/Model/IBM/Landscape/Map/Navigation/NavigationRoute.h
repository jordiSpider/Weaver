#ifndef NAVIGATION_ROUTE_H_
#define NAVIGATION_ROUTE_H_

#include <cstddef>
#include <vector>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "App/Model/IBM/Landscape/Map/Points/PointMap.h"

/** @addtogroup weaver_navigation
 * @{ */

/** @brief A continuous route point paired with its discrete map cell. */
struct NavigationWaypoint
{
	/** @brief Continuous position the route passes through. */
	PointContinuous position;
	/** @brief Discrete map cell associated with the position. */
	PointMap cell;
};

/**
 * @brief Ordered sequence of waypoints from a route's start to its goal.
 *
 * An empty waypoint vector represents the absence of a usable route.
 */
struct NavigationRoute
{
	/** @brief Waypoints in traversal order. */
	std::vector<NavigationWaypoint> waypoints;
};

/** @} */

#endif
