#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/GrowthValidation.h"

#include <cmath>

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Genetics.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/AnimalGrowth.h"
#include "Exceptions/LineInfoException.h"

void GrowthValidation::checkMinimumValue(const AnimalGrowth& growth, const Genetics& genetics)
{
	const auto& growthValue = genetics.getBaseIndividualTraits(BaseTraitType::growth).getPhenotypicValue();
	switch (growth.getIndividualGrowthModel()->getType()) {
		case IndividualGrowthModel::Type::Linear:
			if (growthValue <= 0.0) {
				throwLineInfoException("The value of 'k' is out of range for the Linear model.");
			}
			break;
		case IndividualGrowthModel::Type::VonBertalanffy:
			if (growthValue <= 0.0) {
				throwLineInfoException("The value of 'k' is out of range for the VonBertalanffy model.");
			}
			break;
		case IndividualGrowthModel::Type::Logistic: {
			const PreciseDouble minimumValue = log(genetics.getBaseIndividualTraits(BaseTraitType::lengthAtMaturation).getPhenotypicValue() / growth.getLengthAtBirth().getValue()) / genetics.getBaseIndividualTraits(BaseTraitType::devTime).getPhenotypicValue();
			if (growthValue <= minimumValue) {
				throwLineInfoException("The value of 'k' is out of range for the Logistic model.");
			}
			break;
		}
		case IndividualGrowthModel::Type::Logistic4P:
			if (growthValue <= 0.0) {
				throwLineInfoException("The value of 'k' is out of range for the Logistic4P model.");
			}
			break;
		case IndividualGrowthModel::Type::Exponential:
			if (growthValue <= 0.0) {
				throwLineInfoException("The value of 'k' is out of range for the Exponential model.");
			}
			break;
		default:
			throwLineInfoException("Default case");
	}
}
