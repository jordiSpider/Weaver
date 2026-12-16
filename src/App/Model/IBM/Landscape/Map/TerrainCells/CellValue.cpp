#include "App/Model/IBM/Landscape/Map/TerrainCells/CellValue.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include "App/Model/IBM/Landscape/LivingBeings/Animals/AnimalNonStatistical.h"
#include "App/Model/IBM/Landscape/Map/Geometry/Geometry.h"
#include "App/Model/IBM/Maths/Random.h"

#include <cmath>

using namespace std;



CellValue::CellValue(const Edible* bestEdibility, bool fullCoverage, const RingModel* cellEffectiveArea, const PointMap* const cellPosition, const PointContinuous& cellCenter, 
			const PreciseDouble& totalEdibilityValue, const PreciseDouble& totalPredatoryRiskEdibilityValue, const PreciseDouble& totalConspecificBiomass, unsigned int numberOfFemales, unsigned int numberOfMales, const bool habitatDomain)
	: bestEdibility(bestEdibility), fullCoverage(fullCoverage), cellEffectiveArea(cellEffectiveArea), cellPosition(cellPosition), numberOfFemales(numberOfFemales), numberOfMales(numberOfMales), habitatDomain(habitatDomain), totalEdibilityValue(totalEdibilityValue), totalPredatoryRiskEdibilityValue(totalPredatoryRiskEdibilityValue), totalConspecificBiomass(totalConspecificBiomass), cellCenter(cellCenter)
{
	
}

CellValue::~CellValue()
{
	
}

CellValue::CellValue(const CellValue& other)
	: bestEdibility(other.bestEdibility), fullCoverage(other.fullCoverage), cellEffectiveArea(other.cellEffectiveArea),
	  cellPosition(other.cellPosition), valuePerceived(other.valuePerceived), numberOfFemales(other.numberOfFemales),
	  numberOfMales(other.numberOfMales), habitatDomain(other.habitatDomain), totalEdibilityValue(other.totalEdibilityValue), 
	  totalPredatoryRiskEdibilityValue(other.totalPredatoryRiskEdibilityValue), totalConspecificBiomass(other.totalConspecificBiomass),
	  cellCenter(other.cellCenter)
{

}


void CellValue::calculateValuePerceived(const AnimalNonStatistical& animalWhoIsEvaluating)
{
	const PreciseDouble maximumPatchEdibilityValue = animalWhoIsEvaluating.getMaximumPatchEdibilityValue();
	const PreciseDouble maximumPatchPredationRisk = animalWhoIsEvaluating.getMaximumPatchPredationRisk();
	const PreciseDouble maximumPatchConspecificBiomass = animalWhoIsEvaluating.getMaximumPatchConspecificBiomass();

	const PreciseDouble edibilityValue = (maximumPatchEdibilityValue > 0.0) ? totalEdibilityValue / maximumPatchEdibilityValue : 0.0;
	const PreciseDouble predatoryRiskEdibilityValue = (maximumPatchPredationRisk > 0.0) ? totalPredatoryRiskEdibilityValue / maximumPatchPredationRisk : 0.0;
	const PreciseDouble conspecificBiomass = (maximumPatchConspecificBiomass > 0.0) ? totalConspecificBiomass / maximumPatchConspecificBiomass : 0.0;



	const PreciseDouble cellEvaluationBiomass = animalWhoIsEvaluating.getGenetics().getCellValueIndividualTraits(CellValueTraitType::cellEvaluationBiomass).getPhenotypicValue();
	const PreciseDouble cellEvaluationRisk = 1.0 - cellEvaluationBiomass;

	const PreciseDouble cellEvaluationProConspecific = animalWhoIsEvaluating.getGenetics().getCellValueIndividualTraits(CellValueTraitType::cellEvaluationProConspecific).getPhenotypicValue();
	const PreciseDouble cellEvaluationAntiConspecific = 1.0 - cellEvaluationProConspecific;


	const PreciseDouble cellEdibilityAndRiskEvaluation = cellEvaluationBiomass * edibilityValue - cellEvaluationRisk * predatoryRiskEdibilityValue;
	const PreciseDouble cellConspecificAndAntiEvaluation = cellEvaluationProConspecific * conspecificBiomass - cellEvaluationAntiConspecific * pow(conspecificBiomass, 2);

	const PreciseDouble conspecificWeight = animalWhoIsEvaluating.getGenetics().getCellValueIndividualTraits(CellValueTraitType::conspecificWeight).getPhenotypicValue();


	const PreciseDouble valueReal = cellEdibilityAndRiskEvaluation * (1.0 - conspecificWeight) + cellConspecificAndAntiEvaluation * conspecificWeight;

	const PreciseDouble Pscope = animalWhoIsEvaluating.getSpecies()->getDecisionsBuildingBlock()->getSensoryModel().calculateProbability(
		Geometry::calculateDistanceBetweenPoints(animalWhoIsEvaluating.getPosition(), cellCenter), animalWhoIsEvaluating.getScopeAreaRadius()
	);

	const PreciseDouble error = Random::randomDoubleInRange(-(1.0 - Pscope), (1.0 - Pscope));

	valuePerceived = valueReal + valueReal * error;
}


bool CellValue::operator>(const CellValue& other) const {
	if(habitatDomain)
	{
		if(!other.habitatDomain)
		{
			return true;
		}
	}
	else
	{
		if(other.habitatDomain)
		{
			return false;
		}
	}


	if (numberOfFemales > other.numberOfFemales)
	{
		return true;
	}
	else if (numberOfFemales < other.numberOfFemales)
	{
		return false;
	}


	if (numberOfMales > other.numberOfMales)
	{
		return true;
	}
	else if (numberOfMales < other.numberOfMales)
	{
		return false;
	}


	return valuePerceived > other.valuePerceived;
}

bool CellValue::operator>=(const CellValue& other) const {
	if(habitatDomain)
	{
		if(!other.habitatDomain)
		{
			return true;
		}
	}
	else
	{
		if(other.habitatDomain)
		{
			return false;
		}
	}


	if (numberOfFemales > other.numberOfFemales)
	{
		return true;
	}
	else if (numberOfFemales < other.numberOfFemales)
	{
		return false;
	}


	if (numberOfMales > other.numberOfMales)
	{
		return true;
	}
	else if (numberOfMales < other.numberOfMales)
	{
		return false;
	}


	return valuePerceived >= other.valuePerceived;
}
