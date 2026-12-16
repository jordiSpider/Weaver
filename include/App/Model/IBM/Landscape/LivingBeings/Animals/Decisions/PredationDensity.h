#ifndef PREDATION_DENSITY_H_
#define PREDATION_DENSITY_H_

#include "Misc/Maths/PreciseDouble.h"

namespace PredationDensity
{
	PreciseDouble calculate(const PreciseDouble& predatorMass, const PreciseDouble& preyMass,
		const PreciseDouble& mu, const PreciseDouble& sigma);
}

#endif
