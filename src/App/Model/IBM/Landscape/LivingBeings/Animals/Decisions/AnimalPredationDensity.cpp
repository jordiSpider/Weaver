#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/AnimalPredationDensity.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Animal.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/PredationDensity.h"

namespace
{
	DryMass evaluationMass(const Animal& animal)
	{
		if (animal.getGrowthBuildingBlock().getInstar() != animal.getInstarToEvaluateCells())
		{
			return animal.getSpecies()->getGrowthBuildingBlock().getEggDryMass()
				+ animal.getSpecies()->getGrowthBuildingBlock().getEggDryMass().getValue()
					* animal.getGenetics().getBaseIndividualTraits(BaseTraitType::factorEggMass).getPhenotypicValue();
		}
		return animal.getGrowthBuildingBlock().getCurrentTotalDryMass();
	}
}

PreciseDouble AnimalPredationDensity::calculate(const Animal& predator, const Animal& prey)
{
	const DryMass predatorMass = evaluationMass(predator);
	const DryMass preyMass = evaluationMass(prey);
	const PreciseDouble mu = predator.getGenetics().getProbabilityDensityFunctionIndividualTraits(ProbabilityDensityFunctionTraitType::muForPDF).getPhenotypicValue();
	const PreciseDouble sigma = predator.getGenetics().getProbabilityDensityFunctionIndividualTraits(ProbabilityDensityFunctionTraitType::sigmaForPDF).getPhenotypicValue();
	return PredationDensity::calculate(predatorMass.getValue(), preyMass.getValue(), mu, sigma);
}
