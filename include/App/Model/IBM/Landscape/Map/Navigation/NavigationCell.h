#ifndef NAVIGATION_CELL_H_
#define NAVIGATION_CELL_H_

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class PointMap;

/**
 * @brief Minimal map-cell interface required by route planning.
 * @ingroup weaver_navigation
 *
 * Concrete map cells implement this interface so route algorithms can inspect
 * a cell without depending on the map's storage implementation.
 */
class NavigationCell
{
public:
	/** @brief Allows deletion through the interface. */
	virtual ~NavigationCell() = default;

	/** @brief Gets the discrete map position of this cell.
	 * @return Constant reference to the cell's map position.
	 */
	virtual const PointMap& getPosition() const = 0;
	/** @brief Gets the continuous center point of this cell.
	 * @return Constant reference to the cell's center.
	 */
	virtual const PointContinuous& getCenter() const = 0;
};

#endif
