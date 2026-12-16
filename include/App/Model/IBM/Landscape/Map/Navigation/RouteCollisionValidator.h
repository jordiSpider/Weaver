#ifndef ROUTE_COLLISION_VALIDATOR_H_
#define ROUTE_COLLISION_VALIDATOR_H_

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class NavigationEnvironment;

/** @brief Checks route positions and segments against map traversability.
 * @ingroup weaver_navigation
 */
class RouteCollisionValidator
{
public:
	/** @brief Creates a validator bound to a navigation environment.
	 * @param map Environment used for traversability checks; it must outlive this validator.
	 */
	explicit RouteCollisionValidator(const NavigationEnvironment& map);

	/** @brief Checks whether an animal can occupy a position.
	 * @param position Position to validate.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return True if the position is traversable.
	 */
	bool isPositionTraversable(const PointContinuous& position, const PreciseDouble& animalBodySection) const;

	/** @brief Checks whether an animal can traverse a segment.
	 * @param start Segment start position.
	 * @param end Segment end position.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return True if the complete segment is traversable.
	 */
	bool isSegmentTraversable(const PointContinuous& start, const PointContinuous& end, const PreciseDouble& animalBodySection) const;

private:
	const NavigationEnvironment& map;
};

#endif
