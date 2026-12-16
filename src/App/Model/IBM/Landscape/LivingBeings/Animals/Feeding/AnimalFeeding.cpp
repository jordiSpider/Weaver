#include "App/Model/IBM/Landscape/LivingBeings/Animals/Feeding/AnimalFeeding.h"

#include "App/Model/IBM/Landscape/LivingBeings/Edible.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Feeding/PredationContext.h"

Prey& AnimalFeeding::getCurrentPrey()
{
	return currentPrey;
}

const Prey& AnimalFeeding::getCurrentPrey() const
{
	return currentPrey;
}

void AnimalFeeding::setCurrentPrey(const Prey& prey)
{
	currentPrey = prey;
}

void AnimalFeeding::clearCurrentPrey()
{
	currentPrey = Prey();
}

AnimalFeeding::Candidates& AnimalFeeding::getCandidates()
{
	return candidates;
}

const AnimalFeeding::Candidates& AnimalFeeding::getCandidates() const
{
	return candidates;
}

DryMass AnimalFeeding::capture(const Candidates& prey, const PreciseDouble& remainingVoracity,
	const PointContinuous& position, const PreciseDouble& radius, const PredationContext& context) const
{
	DryMass totalPreyDryMass(0.0);
	for (const auto& candidate : prey)
	{
		Edible& edible = *std::get<0>(candidate);
		const DryMass mass = edible.turnIntoDryMass(std::get<1>(candidate), remainingVoracity);
		edible.onPredated(mass, std::get<2>(candidate), position, radius, context);
		totalPreyDryMass += mass;
	}
	return totalPreyDryMass;
}
