#include "App/Model/IBM/Landscape/Map/Navigation/DestinationSelectionPolicy.h"

#include <algorithm>
#include <limits>
#include <numeric>

#include "App/Model/IBM/Maths/Random.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RoutePlanner.h"

using namespace std;

vector<size_t> RandomizedCandidateSelectionPolicy::rankCandidates(const size_t candidateCount, const function<bool(size_t, size_t)>& isBetter) const
{
	vector<size_t> candidateOrder(candidateCount);
	iota(candidateOrder.begin(), candidateOrder.end(), 0u);

	stable_sort(candidateOrder.begin(), candidateOrder.end(), [&isBetter](const size_t left, const size_t right) {
		return isBetter(left, right);
	});

	// Randomize only comparator-equivalent runs: strictly preferred candidates
	// remain ahead, while ties do not acquire a fixed index-based preference.
	size_t tieStart = 0u;
	while (tieStart < candidateOrder.size())
	{
		size_t tieEnd = tieStart + 1u;
		while (tieEnd < candidateOrder.size()
			&& !isBetter(candidateOrder[tieStart], candidateOrder[tieEnd])
			&& !isBetter(candidateOrder[tieEnd], candidateOrder[tieStart]))
		{
			++tieEnd;
		}

		for (size_t i = tieEnd; i > tieStart + 1u; --i)
		{
			swap(candidateOrder[i - 1u], candidateOrder[tieStart + Random::randomIndex(i - tieStart)]);
		}

		tieStart = tieEnd;
	}

	return candidateOrder;
}

size_t CandidatePriorityRouteSelectionPolicy::selectGoal(const vector<RouteGoal>& goals, const vector<size_t>& reachableGoalIndices, const vector<double>& routeCosts) const
{
	size_t selectedGoalIndex = numeric_limits<size_t>::max();
	for (const size_t goalIndex : reachableGoalIndices)
	{
		if (goalIndex >= goals.size() || goalIndex >= routeCosts.size())
		{
			continue;
		}
		// Lower numeric priority preserves candidate ranking; route cost breaks
		// ties between goals with equal priority.
		if (selectedGoalIndex == numeric_limits<size_t>::max()
			|| goals[goalIndex].priority < goals[selectedGoalIndex].priority
			|| (goals[goalIndex].priority == goals[selectedGoalIndex].priority && routeCosts[goalIndex] < routeCosts[selectedGoalIndex]))
		{
			selectedGoalIndex = goalIndex;
		}
	}
	return selectedGoalIndex;
}
