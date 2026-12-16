#ifndef ANIMAL_HABITAT_H_
#define ANIMAL_HABITAT_H_

#include <vector>
#include <memory>
#include <functional>
#include <tuple>
#include <unordered_map>
#include <utility>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "App/Model/IBM/Landscape/Map/Points/PointMap.h"
#include "App/Model/IBM/Landscape/LivingBeings/Search/AnimalSearchParams.h"
#include "App/Model/IBM/Landscape/LivingBeings/Search/ResourceSearchParams.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/Units/TimeUnits.h"
#include "Misc/Maths/PreciseDouble.h"


class Animal;
class AnimalWorld;
class CellResourceInterface;
class AvailableResource;


/**
 * @typedef ConstAnimalVector
 * @brief Vector of constant pointers to Animal.
 */
typedef std::vector<const Animal*> ConstAnimalVector;

/**
 * @typedef AnimalVector
 * @brief Vector of pointers to Animal.
 */
typedef std::vector<Animal*> AnimalVector;

/**
 * @typedef PartialCoverageAnimals
 * @brief Partial coverage structure for animal search.
 */
typedef std::vector<std::unique_ptr<AnimalVector>> PartialCoverageAnimals;

/**
 * @typedef FullCoverageAnimals
 * @brief Full coverage structure for animal search.
 */
typedef std::vector<std::unique_ptr<std::vector<AnimalVector*>>> FullCoverageAnimals;

/**
 * @typedef SearchableAnimals
 * @brief Pair of partial and full coverage animal vectors.
 */
typedef std::pair<std::unique_ptr<PartialCoverageAnimals>, std::unique_ptr<FullCoverageAnimals>> SearchableAnimals;

/**
 * @typedef ResourcesOnRadius
 * @brief Vector storing resource quantities within a search radius.
 */
typedef std::vector<DryMass> ResourcesOnRadius;

/**
 * @typedef SearchableResources
 * @brief Map of resources with their biomass values for searching.
 */
typedef std::unordered_map<CellResourceInterface*, DryMass> SearchableResources;

/**
 * @typedef EdiblesOnRadius
 * @brief Pair of resources and animals within a radius.
 */
typedef std::pair<std::unique_ptr<ResourcesOnRadius>, SearchableAnimals> EdiblesOnRadius;

/**
 * @typedef SearchableEdibles
 * @brief Pair of searchable resources and searchable animals.
 */
typedef std::pair<std::unique_ptr<SearchableResources>, SearchableAnimals> SearchableEdibles;

/**
 * @typedef PreviousAnimalFunctions
 * @brief Functions to apply to animals before main processing.
 */
using PreviousAnimalFunctions = std::vector<std::function<void(AnimalVector&)>>;

/**
 * @typedef IndividualFunctions
 * @brief Functions to apply to individual animals.
 */
using IndividualFunctions = std::vector<std::function<void(Animal&)>>;

/**
 * @typedef PostAnimalFunctions
 * @brief Functions to apply to animals after main processing.
 */
using PostAnimalFunctions = std::vector<std::function<void(AnimalVector&)>>;

/**
 * @typedef AnimalFunctions
 * @brief Tuple of previous, individual, and post animal functions.
 */
using AnimalFunctions = std::tuple<PreviousAnimalFunctions, IndividualFunctions, PostAnimalFunctions>;

/**
 * @typedef ResourceFunctions
 * @brief Vector of functions to apply to resources.
 */
using ResourceFunctions = std::vector<std::function<void(AvailableResource&, bool, const PointContinuous* const, const PreciseDouble&)>>;


/**
 * @brief Operations an animal needs from the cell that contains it.
 *
 * Lets animals insert, remove, migrate and search around themselves without
 * depending on the concrete terrain cell implementation.
 */
class AnimalHabitat {
public:
	virtual ~AnimalHabitat() = default;

	virtual void insertAnimal(AnimalWorld* const world, Animal* const newAnimal) = 0;

	virtual void eraseAnimal(Animal* const animalToRemove) = 0;

	virtual void changeAnimalToSenesced(AnimalWorld* const world, Animal* targetAnimal, const TimeStep numberOfTimeSteps) = 0;

	virtual void migrateAnimalTo(AnimalWorld* const world, Animal* animalToMigrate, AnimalHabitat* newHabitat, const PointContinuous& newPosition) = 0;

	virtual AnimalHabitat* getCellAtSameResolution(const PointMap& dstPos) = 0;

	virtual void applyFunctionToEdiblesInRadius(
		const PointContinuous& sourcePosition, const PreciseDouble& radius,
		const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
		const std::vector<std::pair<const ResourceSearchParams&, ResourceFunctions>>& resourceFunctions,
		const PreciseDouble& animalBodySection
	) = 0;
};

#endif /* ANIMAL_HABITAT_H_ */
