#ifndef ANIMAL_PREDATION_DENSITY_H_
#define ANIMAL_PREDATION_DENSITY_H_

#include "Misc/Maths/PreciseDouble.h"

class Animal;

namespace AnimalPredationDensity
{
	PreciseDouble calculate(const Animal& predator, const Animal& prey);
}

#endif
