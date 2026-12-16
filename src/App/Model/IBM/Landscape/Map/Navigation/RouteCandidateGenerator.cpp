#include "App/Model/IBM/Landscape/Map/Navigation/RouteCandidateGenerator.h"

#include "App/Model/IBM/Landscape/Map/Navigation/NavigationEnvironment.h"

using namespace std;

vector<PointContinuous> RouteCandidateGenerator::generate(const NavigationEnvironment& map, const PreciseDouble& animalBodySection)
{
	return map.generateRouteCandidatePositions(animalBodySection);
}
