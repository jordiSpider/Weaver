#ifndef ANIMAL_WORLD_H_
#define ANIMAL_WORLD_H_

#include <vector>

#include "App/Model/IBM/Landscape/LivingBeings/Core/EdibleIdGenerator.h"
#include "App/Model/IBM/Physics/Temperature.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/Maths/PreciseDouble.h"


class Map;
class Species;
class ResourceSpecies;
class AnimalNonStatistical;


/**
 * @brief Services an animal needs from the world it lives in.
 *
 * Lets animals depend on this contract instead of on the concrete Landscape.
 */
class AnimalWorld : public EdibleIdGenerator {
public:
	virtual ~AnimalWorld() = default;

	virtual id_type generateAnimalId() = 0;

	virtual void registerAnimal(AnimalNonStatistical* animal) = 0;

	virtual bool isDinosaurs() const = 0;

	virtual const PreciseDouble& getTimeStepsPerDay() const = 0;

	virtual PreciseDouble getMinExploitableResource() const = 0;

	virtual const std::vector<Species*>& getExistingSpecies() const = 0;

	virtual const std::vector<ResourceSpecies*>& getExistingResourceSpecies() const = 0;

	virtual Map* getMutableMap() = 0;

	virtual DryMass calculateMaxVoracityTimeStep(const WetMass& wetMass, const PreciseDouble& conversionToWetMass, const bool hasCapitalBreeding, const DryMass& basalMetabolicDryMassLoss, const PreciseDouble& YodzisA, const PreciseDouble& YodzisB) const = 0;

	virtual PreciseDouble calculatePostTSpeed(const PreciseDouble& speedAfterAllometric, const WetMass& wetMass) const = 0;

	virtual DryMass getBasalMetabolicDryMassLossPerTimeStep(WetMass wetMass, const PreciseDouble& actE_metValue, const bool actE_metThermallyDependent, const PreciseDouble& met_rateValue, const bool met_rateThermallyDependent, const Temperature& tempFromLab, const Temperature& terrainCellTemperature, const PreciseDouble& conversionToWetMass) const = 0;

	virtual DryMass getMetabolicDryMassLossPerTimeStep(WetMass wetMass, const PreciseDouble& proportionOfTimeTheAnimalWasMoving, const PreciseDouble& actE_metValue, const bool actE_metThermallyDependent, const PreciseDouble& met_rateValue, const bool met_rateThermallyDependent, const PreciseDouble& search_areaValue, const Temperature& tempFromLab, const Temperature& terrainCellTemperature, const PreciseDouble& conversionToWetMass) const = 0;
};

#endif /* ANIMAL_WORLD_H_ */
