#ifndef ROUTE_CANDIDATE_GENERATOR_H_
#define ROUTE_CANDIDATE_GENERATOR_H_

#include <vector>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "Misc/Maths/PreciseDouble.h"

class NavigationEnvironment;

/** @brief Generates continuous candidate positions for route search.
 * @ingroup weaver_navigation
 */
class RouteCandidateGenerator
{
public:
	/** @brief Generates route candidates that account for animal clearance.
	 * @param map Environment used to generate candidate positions.
	 * @param animalBodySection Animal body section used for clearance checks.
	 * @return Candidate continuous positions.
	 */
	static std::vector<PointContinuous> generate(const NavigationEnvironment& map, const PreciseDouble& animalBodySection);
};

#endif
