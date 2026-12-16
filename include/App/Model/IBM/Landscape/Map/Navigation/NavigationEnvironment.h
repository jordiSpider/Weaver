#ifndef NAVIGATION_ENVIRONMENT_H_
#define NAVIGATION_ENVIRONMENT_H_

#include <vector>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class PointMap;
class PreciseDouble;
class NavigationCell;

/**
 * @brief Provides the map operations required by animal navigation.
 * @ingroup weaver_navigation
 *
 * A map implementation supplies traversability, candidate generation, and
 * cell lookup without exposing its concrete map or terrain-cell types.
 */
class NavigationEnvironment
{
public:
	/** @brief Allows deletion through the environment interface. */
	virtual ~NavigationEnvironment() = default;

	/** @brief Checks whether an animal can occupy a continuous position.
	 * @param position Position to check.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return True if the position is traversable for the animal.
	 */
	virtual bool isTraversable(const PointContinuous& position, const PreciseDouble& animalBodySection) const = 0;
	/** @brief Checks whether an animal can travel along a continuous segment.
	 * @param start Segment start position.
	 * @param end Segment end position.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return True if the complete segment is traversable for the animal.
	 */
	virtual bool isTraversable(const PointContinuous& start, const PointContinuous& end, const PreciseDouble& animalBodySection) const = 0;
	/** @brief Generates candidate positions for route planning.
	 * @param animalBodySection Animal body section used to filter candidates.
	 * @return Candidate continuous positions in the environment.
	 */
	virtual std::vector<PointContinuous> generateRouteCandidatePositions(const PreciseDouble& animalBodySection) const = 0;
	/** @brief Finds the cell containing a continuous position.
	 * @param position Continuous position to locate.
	 * @return Pointer to the cell, or nullptr when no cell contains the position.
	 */
	virtual NavigationCell* getCell(const PointContinuous& position) const = 0;
	/** @brief Finds a cell from its discrete map position.
	 * @param position Discrete map position to locate.
	 * @return Pointer to the cell, or nullptr when it is not present.
	 */
	virtual NavigationCell* getCell(const PointMap& position) const = 0;
};

#endif
