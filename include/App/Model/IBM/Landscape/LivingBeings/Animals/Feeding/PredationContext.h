#ifndef PREDATION_CONTEXT_H_
#define PREDATION_CONTEXT_H_

#include "Misc/Types.h"

class AnimalWorld;
class PreciseDouble;
class TimeStep;

struct PredationContext
{
	AnimalWorld* landscape;
	const TimeStep& timeStep;
	const PreciseDouble& timeStepsPerDay;
	id_type predatorId;
	bool competitionAmongResourceSpecies;
};

#endif
