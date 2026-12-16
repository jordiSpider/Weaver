#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/InteractionCalibration.h"

#include <cmath>

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Decisions/AnimalSpeciesDecisions.h"

void InteractionCalibration::update(const Instar& evaluatedInstar, const Instar& actualInstar,
	const PreciseDouble& probabilityDensity, const PreciseDouble& interactionRadius,
	AnimalSpeciesDecisions& decisions, CustomIndexedVector<Instar, PreciseDouble>& maximumInteractionArea)
{
	decisions.updateMaximumPDF(evaluatedInstar, probabilityDensity);

	PreciseDouble& instarMaximumInteractionArea = maximumInteractionArea[actualInstar];
	instarMaximumInteractionArea = fmax(instarMaximumInteractionArea, interactionRadius);
}
