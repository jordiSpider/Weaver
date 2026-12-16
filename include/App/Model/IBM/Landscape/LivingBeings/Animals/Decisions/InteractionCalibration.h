#ifndef INTERACTION_CALIBRATION_H_
#define INTERACTION_CALIBRATION_H_

#include "App/Model/IBM/Landscape/LivingBeings/Core/Instar.h"
#include "Misc/Maths/PreciseDouble.h"
#include "Misc/CustomIndexedVector.h"

class AnimalSpeciesDecisions;

namespace InteractionCalibration
{
	void update(const Instar& evaluatedInstar, const Instar& actualInstar,
		const PreciseDouble& probabilityDensity, const PreciseDouble& interactionRadius,
		AnimalSpeciesDecisions& decisions, CustomIndexedVector<Instar, PreciseDouble>& maximumInteractionArea);
}

#endif
