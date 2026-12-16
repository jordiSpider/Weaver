#ifndef ROUTE_COST_POLICY_H_
#define ROUTE_COST_POLICY_H_

#include "Misc/Maths/PreciseDouble.h"
#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class AnimalNonStatistical;
class NavigationCell;

/** @addtogroup weaver_navigation
 * @{ */

/**
 * @brief Supplies transition costs and remaining-cost estimates to planners.
 *
 * Implementations should use compatible units for transition costs and
 * estimates. Animal-specific costs can inspect the supplied animal.
 */
class RouteCostPolicy
{
public:
	/** @brief Allows deletion through the policy interface. */
	virtual ~RouteCostPolicy() = default;
	/** @brief Calculates the cost of moving between two cells.
	 * @param from Cell being left.
	 * @param to Cell being entered.
	 * @param animal Animal for which the cost is evaluated.
	 * @return Transition cost.
	 */
	virtual PreciseDouble calculateTransitionCost(const NavigationCell& from, const NavigationCell& to, const AnimalNonStatistical& animal) const = 0;
	/** @brief Estimates the remaining cost between two cells.
	 * @param from Current cell.
	 * @param goal Goal cell.
	 * @param animal Animal for which the estimate is evaluated.
	 * @return Estimated remaining cost.
	 */
	virtual PreciseDouble estimateRemainingCost(const NavigationCell& from, const NavigationCell& goal, const AnimalNonStatistical& animal) const = 0;
	/** @brief Calculates transition cost using exact endpoint positions.
	 * @param fromPosition Exact position being left.
	 * @param from Cell being left.
	 * @param toPosition Exact position being entered.
	 * @param to Cell being entered.
	 * @param animal Animal for which the cost is evaluated.
	 * @return Transition cost; the default implementation delegates to the cell-based overload.
	 */
	virtual PreciseDouble calculateTransitionCost(const PointContinuous& fromPosition, const NavigationCell& from, const PointContinuous& toPosition, const NavigationCell& to, const AnimalNonStatistical& animal) const;
	/** @brief Estimates remaining cost using exact endpoint positions.
	 * @param fromPosition Exact current position.
	 * @param from Current cell.
	 * @param goalPosition Exact goal position.
	 * @param goal Goal cell.
	 * @param animal Animal for which the estimate is evaluated.
	 * @return Estimated remaining cost; the default implementation delegates to the cell-based overload.
	 */
	virtual PreciseDouble estimateRemainingCost(const PointContinuous& fromPosition, const NavigationCell& from, const PointContinuous& goalPosition, const NavigationCell& goal, const AnimalNonStatistical& animal) const;
};

/** @brief Route cost policy based on Euclidean distance. */
class EuclideanRouteCostPolicy final : public RouteCostPolicy
{
public:
	/** @brief Calculates the Euclidean distance between cell centers.
	 * @param from Cell being left.
	 * @param to Cell being entered.
	 * @param animal Animal for which the cost is evaluated (unused).
	 * @return Euclidean transition cost.
	 */
	PreciseDouble calculateTransitionCost(const NavigationCell& from, const NavigationCell& to, const AnimalNonStatistical& animal) const override;
	/** @brief Estimates the Euclidean distance between cell centers.
	 * @param from Current cell.
	 * @param goal Goal cell.
	 * @param animal Animal for which the estimate is evaluated (unused).
	 * @return Euclidean remaining-cost estimate.
	 */
	PreciseDouble estimateRemainingCost(const NavigationCell& from, const NavigationCell& goal, const AnimalNonStatistical& animal) const override;
	/** @brief Calculates distance between exact continuous endpoint positions.
	 * @param fromPosition Exact position being left.
	 * @param from Cell being left (unused by this policy).
	 * @param toPosition Exact position being entered.
	 * @param to Cell being entered (unused by this policy).
	 * @param animal Animal for which the cost is evaluated (unused).
	 * @return Euclidean transition cost.
	 */
	PreciseDouble calculateTransitionCost(const PointContinuous& fromPosition, const NavigationCell& from, const PointContinuous& toPosition, const NavigationCell& to, const AnimalNonStatistical& animal) const override;
	/** @brief Estimates distance from an exact current position to the exact goal.
	 * @param fromPosition Exact current position.
	 * @param from Current cell (unused by this policy).
	 * @param goalPosition Exact goal position.
	 * @param goal Goal cell (unused by this policy).
	 * @param animal Animal for which the estimate is evaluated (unused).
	 * @return Euclidean remaining-cost estimate.
	 */
	PreciseDouble estimateRemainingCost(const PointContinuous& fromPosition, const NavigationCell& from, const PointContinuous& goalPosition, const NavigationCell& goal, const AnimalNonStatistical& animal) const override;
};

/** @} */

#endif
