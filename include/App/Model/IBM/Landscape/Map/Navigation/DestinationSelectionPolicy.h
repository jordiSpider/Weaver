#ifndef DESTINATION_SELECTION_POLICY_H_
#define DESTINATION_SELECTION_POLICY_H_

#include <cstddef>
#include <functional>
#include <vector>

struct RouteGoal;

/** @addtogroup weaver_navigation
 * @{ */

/**
 * @brief Ranks ecological destination candidates before route planning.
 *
 * Implementations return candidate indices in the order they should be
 * considered. This policy ranks animal decision candidates, not route goals.
 */
class DestinationSelectionPolicy
{
public:
	/** @brief Allows deletion through the policy interface. */
	virtual ~DestinationSelectionPolicy() = default;
	/** @brief Produces a preferred ordering of candidate indices.
	 * @param candidateCount Number of available candidates.
	 * @param isBetter Comparator defining which candidate is preferred.
	 * @return Candidate indices in selection order.
	 */
	virtual std::vector<size_t> rankCandidates(size_t candidateCount, const std::function<bool(size_t, size_t)>& isBetter) const = 0;
};

/** @brief Destination ranking that randomizes the order of candidates. */
class RandomizedCandidateSelectionPolicy final : public DestinationSelectionPolicy
{
public:
	/** @brief Ranks candidates while allowing randomized selection order.
	 * @param candidateCount Number of available candidates.
	 * @param isBetter Comparator defining candidate preference.
	 * @return Candidate indices in randomized selection order.
	 */
	std::vector<size_t> rankCandidates(size_t candidateCount, const std::function<bool(size_t, size_t)>& isBetter) const override;
};

/**
 * @brief Selects one route goal from the goals that the planner can reach.
 *
 * This policy runs after route feasibility and route costs have been
 * determined; it does not rank ecological destination candidates.
 */
class RouteDestinationSelectionPolicy
{
public:
	/** @brief Allows deletion through the policy interface. */
	virtual ~RouteDestinationSelectionPolicy() = default;
	/** @brief Chooses a goal among the reachable goals.
	 * @param goals All candidate goals, indexed by the supplied indices.
	 * @param reachableGoalIndices Indices of goals with a valid route.
	 * @param routeCosts Route cost corresponding to each goal index.
	 * @return Selected index into goals, or goals.size() if none is selected.
	 */
	virtual size_t selectGoal(const std::vector<RouteGoal>& goals, const std::vector<size_t>& reachableGoalIndices, const std::vector<double>& routeCosts) const = 0;
};

/** @brief Chooses the reachable goal with the best candidate priority. */
class CandidatePriorityRouteSelectionPolicy final : public RouteDestinationSelectionPolicy
{
public:
	/** @brief Selects the reachable goal with the lowest numeric priority, breaking ties by route cost.
	 * @param goals All candidate goals.
	 * @param reachableGoalIndices Indices of goals with a valid route.
	 * @param routeCosts Route cost corresponding to each goal index.
	 * @return Selected goal index, or goals.size() if no goal is reachable.
	 */
	size_t selectGoal(const std::vector<RouteGoal>& goals, const std::vector<size_t>& reachableGoalIndices, const std::vector<double>& routeCosts) const override;
};

/** @} */

#endif
