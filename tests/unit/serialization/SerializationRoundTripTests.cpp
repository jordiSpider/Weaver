#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <memory>
#include <sstream>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <variant>

#include <rapidcsv.h>

#include "App/Model/IBM/Landscape/LivingBeings/Animals/AnimalSignature.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/Model/LinearIndividualGrowthModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/Model/ExponentialIndividualGrowthModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/Model/Logistic4PIndividualGrowthModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/Model/LogisticIndividualGrowthModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/Model/VonBertalanffyIndividualGrowthModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/FeedingPreferences.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Growth/AnimalSpeciesGrowth.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpeciesID.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Allele.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Chromosome.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Genome.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Locus.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/AnimalSpeciesGenetics.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Decisions/AnimalSpeciesDecisions.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Growth/AnimalNonStatisticalGrowth.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/BaseTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/DefinitionSection/IndividualLevelTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/DefinitionSection/SpeciesLevelTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Traits/IndividualTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Traits/IndividualTraitTemperatureSectionVariant.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/PreferencesTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/CellValueTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/ProbabilityDensityFunctionTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/EdibilityValueWeightTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/PredationProbabilityWeightTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/EscapeProbabilityWeightTrait.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/TemperatureSection/TempSizeRuleTraitTemperatureSection.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/TemperatureSection/PawarTraitTemperatureSection.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Genetics/Traits/PawarIndividualTraitTemperatureSection.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Decisions/SensoryModel.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/Instar.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/OntogeneticLink.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/SpeciesId.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Prey.h"
#include "App/Model/IBM/Landscape/LivingBeings/Resources/Species/ResourceSpecies.h"
#include "App/Model/IBM/Landscape/LivingBeings/Resources/Species/Growth/ResourceSpeciesGrowth.h"
#include "App/Model/IBM/Landscape/LivingBeings/Growth/EdibleGrowth.h"
#include "App/Model/IBM/Landscape/LivingBeings/Search/ResourceSignature.h"
#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "App/Model/IBM/Landscape/Map/Points/PointMap.h"
#include "App/Model/IBM/Landscape/Map/MapWorld.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/Points/PointSpatialTree.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/LivingBeings/Animals/SpatialTreeAnimal.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/BranchTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/LeafTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/RootTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/Resources/BranchCellResource.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/Resources/Growth/BranchCellResourceGrowth.h"
#include "App/Model/IBM/Landscape/Map/Patches/Source/PathSource.h"
#include "App/Model/IBM/Landscape/Map/Patches/Source/ResourceSource.h"
#include "App/Model/IBM/Landscape/Map/Patches/Source/MoistureSource.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/HabitatDomain/CellHabitatDomain.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Moisture/CellMoisture.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Obstacle/CellObstacle.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Resources/CellResource.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Resources/Growth/CellResourceGrowth.h"
#include "App/Model/IBM/Maths/Dynamics/Decay/LinealDecay.h"
#include "App/Model/IBM/Maths/Dynamics/Decay/NonDecay.h"
#include "App/Model/IBM/Maths/Dynamics/MassBased/GrowthRateDynamics.h"
#include "App/Model/IBM/Maths/Dynamics/NonMassBased/CycleDynamics.h"
#include "App/Model/IBM/Maths/Dynamics/NonMassBased/NonDynamics.h"
#include "App/Model/IBM/Maths/Dynamics/NonMassBased/PulseDynamics.h"
#include "App/Model/IBM/Physics/Temperature.h"
#include "Misc/Maths/PreciseDouble.h"
#include "Misc/LogManager.h"
#include "Misc/StableUnorderedMap.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/Units/TimeUnits.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Generation.h"
#include "SerializationRoundTrip.h"

namespace {

template <typename ArchivePair>
class SerializationRoundTripTests : public ::testing::Test {};

using SerializationArchiveTypes = ::testing::Types<
	serialization_test::TextArchives,
	serialization_test::BinaryArchives>;
TYPED_TEST_SUITE(SerializationRoundTripTests, SerializationArchiveTypes);

struct FeedingPreferencesSerializationValue
{
	FeedingPreferences value;

	template <typename Archive>
	void serialize(Archive& archive, const unsigned int)
	{
		value.serializeFields(archive);
	}
};

template <typename ArchivePair, typename T>
std::string serializeToString(const T& value)
{
	std::stringstream stream;
	{
		typename ArchivePair::Output archive(stream);
		archive << value;
	}
	return stream.str();
}

TYPED_TEST(SerializationRoundTripTests, StableUnorderedMapSerializesInKeyOrder)
{
	StableUnorderedMap<int, std::vector<int>> first;
	StableUnorderedMap<int, std::vector<int>> second;
	first.reserve(8);
	second.reserve(64);

	first.emplace(9, std::vector<int>{90, 91});
	first.emplace(2, std::vector<int>{20});
	first.emplace(5, std::vector<int>{50, 51, 52});
	second.emplace(5, std::vector<int>{50, 51, 52});
	second.emplace(9, std::vector<int>{90, 91});
	second.emplace(2, std::vector<int>{20});

	EXPECT_EQ(serializeToString<TypeParam>(first), serializeToString<TypeParam>(second));

	const auto restored = serialization_test::roundTrip<TypeParam>(first);
	ASSERT_EQ(restored.size(), first.size());
	for (const auto& entry : first) {
		const auto restoredEntry = restored.find(entry.first);
		ASSERT_NE(restoredEntry, restored.end());
		EXPECT_EQ(restoredEntry->second, entry.second);
	}

	std::unordered_map<int, std::vector<int>> legacyMap(first.begin(), first.end());
	const auto legacyArchive = serializeToString<TypeParam>(legacyMap);
	std::istringstream legacyInput(legacyArchive);
	StableUnorderedMap<int, std::vector<int>> restoredLegacy;
	{
		typename TypeParam::Input archive(legacyInput);
		archive >> restoredLegacy;
	}
	EXPECT_EQ(restoredLegacy.size(), first.size());
	for (const auto& entry : first) {
		const auto restoredEntry = restoredLegacy.find(entry.first);
		ASSERT_NE(restoredEntry, restoredLegacy.end());
		EXPECT_EQ(restoredEntry->second, entry.second);
	}

	const auto stableArchive = serializeToString<TypeParam>(first);
	std::istringstream stableInput(stableArchive);
	std::unordered_map<int, std::vector<int>> restoredStandard;
	{
		typename TypeParam::Input archive(stableInput);
		archive >> restoredStandard;
	}
	EXPECT_EQ(restoredStandard.size(), first.size());
	for (const auto& entry : first) {
		const auto restoredEntry = restoredStandard.find(entry.first);
		ASSERT_NE(restoredEntry, restoredStandard.end());
		EXPECT_EQ(restoredEntry->second, entry.second);
	}
}

class ScopedLogHandlerOverride
{
public:
	ScopedLogHandlerOverride()
		: previousHandler(std::move(LogManager::handler))
	{
		LogManager::setHandler([](const LogManager::LogMessage&) {});
	}

	~ScopedLogHandlerOverride()
	{
		LogManager::setHandler(std::move(previousHandler));
	}

private:
	LogManager::LogHandler previousHandler;
};

nlohmann::json makeSmallAnimalSpeciesGeneticsConfig()
{
	const nlohmann::json traitDefinition{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 1.25}}},
		{"temperature", {{"dependent", false}}}};
	const auto makeTraitDefinitions = [&traitDefinition](const std::vector<std::string>& names) {
		auto definitions = nlohmann::json::object();
		for (const std::string& name : names) {
			definitions[name] = traitDefinition;
		}
		return definitions;
	};

	const nlohmann::json traitDefinitions{
		{"base", makeTraitDefinitions(BaseTrait::getTraitStrVector())},
		{"cellValue", makeTraitDefinitions(CellValueTrait::getTraitStrVector())},
		{"probabilityDensityFunction", makeTraitDefinitions(ProbabilityDensityFunctionTrait::getTraitStrVector())},
		{"decisions", {
			{"preferences", makeTraitDefinitions(PreferencesTrait::getTraitStrVector())},
			{"edibilityValueWeight", makeTraitDefinitions(EdibilityValueWeightTrait::getTraitStrVector())},
			{"escapeProbabilityWeight", makeTraitDefinitions(EscapeProbabilityWeightTrait::getTraitStrVector())},
			{"predationProbabilityWeight", makeTraitDefinitions(PredationProbabilityWeightTrait::getTraitStrVector())}}}};

	return {
		{"numberOfLociPerTrait", 7},
		{"numberOfAllelesPerLocus", 5},
		{"numberOfChiasmasPerChromosome", 2},
		{"modules", {
			{"traitsPerModule", 3},
			{"correlationCoefficientRhoPerModule", nlohmann::json::array()}}},
		{"traits", {
			{"definition", traitDefinitions},
			{"individualLevelTraitsOrder", nlohmann::json::array()}}},
		{"modifyAlleles", nlohmann::json::array()}};
}

nlohmann::json makeSmallAnimalSpeciesGrowthConfig()
{
	return {
		{"femaleWetMass", 10.0},
		{"eggDryMass", {
			{"eggDryMassFromEquation", false},
			{"equationParameters", {{"coefficient", 0.0}, {"scale", 0.0}}},
			{"value", 0.1}}},
		{"growthModel", {
			{"defaultAtTempFromLab", {{"model", "Linear"}, {"A", 0.0}}},
			{"temperature", {
				{"dependent", false},
				{"growthModelThermalChanges", nlohmann::json::array()}}}}},
		{"instarFirstReproduction", 2},
		{"ageVector", {1.5, 2.5, 3.5}},
		{"maxPlasticityKVonBertalanffy", 0.3},
		{"minPlasticityKVonBertalanffy", 0.1},
		{"coefficientForMassAforMature", 0.02},
		{"scaleForMassBforMature", 2.5},
		{"coefficientForMassA", 0.01},
		{"scaleForMassB", 2.0},
		{"betaScaleTank", 1.2},
		{"excessInvestInSize", 0.4},
		{"eggsPerBatch", {
			{"eggsPerBatchFromEquation", false},
			{"equationParameters", {
				{"interceptForEggBatchFromEquation", 0.0},
				{"slopeForEggBatchFromEquation", 0.0}}},
			{"value", 7.0}}},
		{"capitalBreeding", {
			{"enabled", false},
			{"capitalBreedingParams", {
				{"timeOfReproEventDuringCapitalBreeding", 0.0},
				{"numberOfCapitalBreeds", 0}}}}},
		{"assignedForMolt", 0.25},
		{"habitatShift", {3}},
		{"habitatShiftFactor", 12.0},
		{"moltingAgeThreshold", 1.25}};
}

nlohmann::json makeSmallAnimalSpeciesDecisionsConfig()
{
	return {
		{"sensoryModel", {{"beta", 2.5}}},
		{"predationProbability", {
			{"additiveMechanism", true},
			{"isRemainingWeightNull", false},
			{"useGlobalMaximumPreyVoracity", true},
			{"escapeProbability", {
				{"additiveMechanism", true},
				{"isRemainingWeightNull", false},
				{"cVelocity", 0.25}}}}},
		{"edibilityValue", {
			{"additiveMechanism", true},
			{"isRemainingWeightNull", false},
			{"qualityResourceAssessment", true}}},
		{"decisionWithinPatch", {{"killProbability", 0.65}}},
		{"decisionAmongPatches", {{"weightIndividualToGlobalAssessment", 0.35}}}};
}

nlohmann::json makeSmallAnimalSpeciesConfig()
{
	return {
		{"name", "SerializationTestAnimal"},
		{"genetics", makeSmallAnimalSpeciesGeneticsConfig()},
		{"growthModule", makeSmallAnimalSpeciesGrowthConfig()},
		{"conversionToWetMass", {2.0, 2.5, 3.0}},
		{"tempFromLab", 20.0},
		{"decisions", makeSmallAnimalSpeciesDecisionsConfig()},
		{"individualsPerInstar", {4U, 2U, 1U}},
		{"defaultHuntingMode", "grazer"},
		{"activatedHandling", true},
		{"sexualType", "diploid"},
		{"debug", {
			{"forcePresenceAllResourcesInvolved", true},
			{"surviveWithoutFood", false}}},
		{"preserveLeftovers", true},
		{"YodzisA", 0.1},
		{"YodzisB", 0.75},
		{"poreUsePerInstar", {0.1, 0.2, 0.3}},
		{"statisticsIndividualsPerInstar", 10U},
		{"habitatShiftBeforeBreeding", true},
		{"habitatShiftBeforeBreedingFactor", 1.5},
		{"habitatShiftAfterBreeding", true},
		{"habitatShiftAfterBreedingFactor", 2.5},
		{"minRelativeHumidityThreshold", {0.1, 0.2, 0.3}},
		{"plasticityDueToConditionSearch", 0.25},
		{"plasticityDueToConditionSpeed", 0.35},
		{"daysWithoutFoodForMetabolicDownregulation", 2.0},
		{"percentageMetabolicDownregulation", 0.4},
		{"percentageCostForMetabolicDownregulationVoracity", 0.2},
		{"percentageCostForMetabolicDownregulationSearchArea", 0.3},
		{"percentageCostForMetabolicDownregulationSpeed", 0.4},
		{"sexRatio", 0.5},
		{"femaleMaxReproductionEvents", 2U},
		{"maleMaxReproductionEvents", 3U},
		{"maleMobility", 0.8},
		{"activityUnderPredationRisk", 0.6},
		{"probabilityDeathFromBackground", {0.01, 0.02, 0.03}},
		{"requiredRepresentAllPossibleAlleles", false}};
}

nlohmann::json makeSmallMoistureSourceConfig()
{
	return {
		{"temperatureDynamics", {{"cycle", {10.0, 15.0, 20.0}}}},
		{"relativeHumidityDynamics", {
			{"dynamicsType", "Cycle"},
			{"cycleParams", {{"cycle", {0.2, 0.5, 0.8}}}}}},
		{"maximumResourceCapacityDensity", 12.5},
		{"inEnemyFreeSpace", true},
		{"inCompetitorFreeSpace", false}};
}

class SerializationMapWorld final : public MapWorld
{
public:
	id_type generateEdibleId() override { return nextId++; }
	id_type generateAnimalId() override { return nextId++; }
	id_type generateResourceId() override { return nextId++; }
	void registerAnimal(AnimalNonStatistical*) override {}
	bool isDinosaurs() const override { return false; }
	const PreciseDouble& getTimeStepsPerDay() const override { return timeStepsPerDay; }
	PreciseDouble getMinExploitableResource() const override { return PreciseDouble(0.0); }
	const std::vector<Species*>& getExistingSpecies() const override { return species; }
	const std::vector<ResourceSpecies*>& getExistingResourceSpecies() const override
	{
		return resourceSpecies;
	}
	const Map* getMap() const override { return nullptr; }
	Map* getMutableMap() override { return nullptr; }
	DryMass calculateMaxVoracityTimeStep(
		const WetMass&, const PreciseDouble&, const bool, const DryMass&,
		const PreciseDouble&, const PreciseDouble&) const override
	{
		return DryMass(PreciseDouble(0.0));
	}
	PreciseDouble calculatePostTSpeed(const PreciseDouble& speed, const WetMass&) const override
	{
		return speed;
	}
	DryMass getBasalMetabolicDryMassLossPerTimeStep(
		WetMass, const PreciseDouble&, const bool, const PreciseDouble&, const bool,
		const Temperature&, const Temperature&, const PreciseDouble&) const override
	{
		return DryMass(PreciseDouble(0.0));
	}
	DryMass getMetabolicDryMassLossPerTimeStep(
		WetMass, const PreciseDouble&, const PreciseDouble&, const bool,
		const PreciseDouble&, const bool, const PreciseDouble&, const Temperature&,
		const Temperature&, const PreciseDouble&) const override
	{
		return DryMass(PreciseDouble(0.0));
	}
	bool getCompetitionAmongResourceSpecies() const override { return false; }

private:
	id_type nextId{1U};
	const PreciseDouble timeStepsPerDay{1.0};
	std::vector<Species*> species;
	std::vector<ResourceSpecies*> resourceSpecies;
};

TYPED_TEST(SerializationRoundTripTests, PreservesTimeStepValues)
{
	for (const unsigned int value : {0U, 1U, std::numeric_limits<unsigned int>::max()}) {
		const TimeStep original(value);
		const TimeStep restored = serialization_test::roundTrip<TypeParam>(original);
		EXPECT_EQ(restored.getValue(), value);
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesFractionalDay)
{
	const Day original(PreciseDouble(12.375));
	const Day restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), 12.375);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPreciseDouble)
{
	const PreciseDouble original(-1.23456789012345);
	const PreciseDouble restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.getValue(), original.getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesDryMass)
{
	const DryMass original(PreciseDouble(0.123456789012345));
	const DryMass restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), original.getValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesWetMass)
{
	const WetMass original(PreciseDouble(2.718281828459045));
	const WetMass restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), original.getValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesLength)
{
	const Length original(PreciseDouble(987.654321012345));
	const Length restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), original.getValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesAllTemperatureScales)
{
	Temperature original(PreciseDouble(12.5));
	original.setTemperatureKelvin(PreciseDouble(319.75));

	const Temperature restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(
		restored.getTemperatureCelsius().getValue(),
		original.getTemperatureCelsius().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getTemperatureFahrenheit().getValue(),
		original.getTemperatureFahrenheit().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getTemperatureKelvin().getValue(),
		original.getTemperatureKelvin().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesInstarValues)
{
	for (const unsigned int value : {1U, 2U, std::numeric_limits<unsigned int>::max()}) {
		const Instar original(value);
		const Instar restored = serialization_test::roundTrip<TypeParam>(original);
		EXPECT_EQ(restored.getValue(), original.getValue());
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesSpeciesIdValues)
{
	for (const id_type value : {id_type{0}, id_type{1}, std::numeric_limits<id_type>::max()}) {
		const SpeciesId original(value);
		const SpeciesId restored = serialization_test::roundTrip<TypeParam>(original);
		EXPECT_EQ(restored.getValue(), original.getValue());
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesPointContinuousCoordinates)
{
	const std::array<double, 3> coordinates{12.5, -3.25, 99.875};
	PointContinuous original;
	for (unsigned char axis = 0; axis < DIMENSIONS; ++axis) {
		setPositionAxisValue(original, axis, PreciseDouble(coordinates[axis]));
	}

	const PointContinuous restored = serialization_test::roundTrip<TypeParam>(original);
	for (unsigned char axis = 0; axis < DIMENSIONS; ++axis) {
		EXPECT_DOUBLE_EQ(
			getPositionAxisValue(restored, axis).getValue(),
			coordinates[axis]);
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesPointMapCoordinates)
{
	std::vector<unsigned int> coordinates(static_cast<std::size_t>(DIMENSIONS));
	for (std::size_t axis = 0; axis < coordinates.size(); ++axis) {
		coordinates[axis] = 17U + static_cast<unsigned int>(axis) * 23U;
	}
	const PointMap original(coordinates);
	const PointMap restored = serialization_test::roundTrip<TypeParam>(original);

	EXPECT_EQ(restored, original);
	ASSERT_EQ(restored.getAxisValues().size(), coordinates.size());
	for (std::size_t axis = 0; axis < coordinates.size(); ++axis) {
		EXPECT_EQ(restored.getAxisValues()[axis], coordinates[axis]);
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesIdValues)
{
	for (const id_type value : {id_type{0}, id_type{1}, std::numeric_limits<id_type>::max()}) {
		const AnimalSpeciesID original(value);
		const AnimalSpeciesID restored = serialization_test::roundTrip<TypeParam>(original);
		EXPECT_EQ(restored.getValue(), original.getValue());
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesOntogeneticLinkState)
{
	const OntogeneticLink inedibleOriginal;
	OntogeneticLink inedibleRestored;
	serialization_test::roundTrip<TypeParam>(inedibleOriginal, inedibleRestored);
	EXPECT_FALSE(inedibleRestored.getEdible());
	EXPECT_DOUBLE_EQ(inedibleRestored.getPreference().getValue(), 0.0);
	EXPECT_DOUBLE_EQ(inedibleRestored.getProfitability().getValue(), 0.0);

	OntogeneticLink edibleOriginal;
	edibleOriginal.setInfo(PreciseDouble(0.375), PreciseDouble(2.625));
	OntogeneticLink edibleRestored;
	serialization_test::roundTrip<TypeParam>(edibleOriginal, edibleRestored);
	EXPECT_TRUE(edibleRestored.getEdible());
	EXPECT_DOUBLE_EQ(
		edibleRestored.getPreference().getValue(),
		edibleOriginal.getPreference().getValue());
	EXPECT_DOUBLE_EQ(
		edibleRestored.getProfitability().getValue(),
		edibleOriginal.getProfitability().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesOntogeneticLinkTable)
{
	FeedingPreferences::Links original(2U);
	const SpeciesId firstSpecies(0U);
	const SpeciesId secondSpecies(1U);
	original[firstSpecies].resize(2U);
	original[secondSpecies].resize(1U);
	original[firstSpecies][Instar(2U)].setInfo(
		PreciseDouble(0.375), PreciseDouble(2.625));
	original[secondSpecies][Instar(1U)].setInfo(
		PreciseDouble(0.875), PreciseDouble(1.25));

	const auto restored = serialization_test::roundTrip<TypeParam>(original);
	ASSERT_EQ(restored.size(), 2U);
	ASSERT_EQ(restored[firstSpecies].size(), 2U);
	ASSERT_EQ(restored[secondSpecies].size(), 1U);
	EXPECT_FALSE(restored[firstSpecies][Instar(1U)].getEdible());
	EXPECT_DOUBLE_EQ(
		restored[firstSpecies][Instar(2U)].getPreference().getValue(), 0.375);
	EXPECT_DOUBLE_EQ(
		restored[firstSpecies][Instar(2U)].getProfitability().getValue(), 2.625);
	EXPECT_DOUBLE_EQ(
		restored[secondSpecies][Instar(1U)].getPreference().getValue(), 0.875);
	EXPECT_DOUBLE_EQ(
		restored[secondSpecies][Instar(1U)].getProfitability().getValue(), 1.25);
}

TYPED_TEST(SerializationRoundTripTests, PreservesInstarBooleanVector)
{
	CustomIndexedVector<Instar, bool> original(3U, false);
	original[Instar(1U)] = true;
	original[Instar(3U)] = true;

	const auto restored = serialization_test::roundTrip<TypeParam>(original);
	ASSERT_EQ(restored.size(), 3U);
	EXPECT_TRUE(restored[Instar(1U)]);
	EXPECT_FALSE(restored[Instar(2U)]);
	EXPECT_TRUE(restored[Instar(3U)]);
}

TYPED_TEST(SerializationRoundTripTests, PreservesFeedingPreferencesHistory)
{
	const SpeciesId speciesId(0U);
	const Instar instar(1U);
	FeedingPreferences::Links links(1U);
	links[speciesId].resize(1U);
	links[speciesId][instar].setInfo(PreciseDouble(0.6), PreciseDouble(2.0));

	FeedingPreferencesSerializationValue original;
	original.value.initialize(links, 2U);
	FeedingPreferences::Masses assimilatedBySpecies(1U);
	FeedingPreferences::Masses eatenBySpecies(1U);
	assimilatedBySpecies[speciesId].resize(1U);
	eatenBySpecies[speciesId].resize(1U);
	assimilatedBySpecies[speciesId][instar] = DryMass(PreciseDouble(0.25));
	eatenBySpecies[speciesId][instar] = DryMass(PreciseDouble(0.4));
	original.value.recordIngestion(
		links,
		assimilatedBySpecies,
		DryMass(PreciseDouble(1.0)),
		eatenBySpecies,
		DryMass(PreciseDouble(1.0)),
		false,
		PreciseDouble(0.5));

	const auto restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_DOUBLE_EQ(restored.value.getPreference(speciesId, instar).getValue(), 0.4);
	EXPECT_DOUBLE_EQ(restored.value.getMeanExperience(speciesId, instar).getValue(), 0.2);
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSignature)
{
	AnimalSignature::configureBits(5, 3);
	const AnimalSignature original(
		LifeStage::SHOCKED,
		AnimalSpeciesID(2),
		Instar(4),
		Gender::HERMAPHRODITE);

	const AnimalSignature restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_EQ(restored.getValue(), original.getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesResourceIdAndSignature)
{
	const ResourceSpecies::ResourceID originalId(173);
	const ResourceSpecies::ResourceID restoredId =
		serialization_test::roundTrip<TypeParam>(originalId);
	EXPECT_EQ(restoredId.getValue(), originalId.getValue());

	const ResourceSignature originalSignature(originalId);
	const ResourceSignature restoredSignature =
		serialization_test::roundTrip<TypeParam>(originalSignature);
	EXPECT_EQ(restoredSignature.getValue(), originalSignature.getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesPointSpatialTreeCoordinatesAndDepth)
{
	std::vector<unsigned int> coordinates(DIMENSIONS);
	for (unsigned int axis = 0; axis < DIMENSIONS; ++axis) {
		coordinates[axis] = 17U + axis * 13U;
	}
	const PointSpatialTree original(coordinates, 7U);

	const PointSpatialTree restored = serialization_test::roundTrip<TypeParam>(original);
	EXPECT_EQ(restored.getAxisValues(), coordinates);
	EXPECT_EQ(restored.getDepth(), 7U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesSpatialTreeCheckpointState)
{
	MoistureSource moistureSource(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	const nlohmann::json mapConfig{
		{"minCellSize", 1.0},
		{"numberOfCellsAxisX", 4U},
		{"numberOfCellsAxisY", 4U}};
	SpatialTree original(mapConfig, nlohmann::json::object(), &moistureSource);
	const PointMap targetCellPosition(std::vector<unsigned int>{1U, 2U});
	TerrainCell* originalCell = original.getCell(targetCellPosition);
	ASSERT_NE(originalCell, nullptr);
	originalCell->getMutablePatchApplicator().getMutableCellObstacle().applySource(53U, true);

	Map* originalMap = &original;
	Map* restoredMap = nullptr;
	serialization_test::roundTrip<TypeParam>(originalMap, restoredMap);
	const std::unique_ptr<Map> restoredMapOwner(restoredMap);
	ASSERT_NE(restoredMapOwner, nullptr);
	auto* restored = dynamic_cast<SpatialTree*>(restoredMapOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getNumberOfCellsPerAxis(), 4U);
	EXPECT_EQ(restored->getNumberOfCellsByAxis(0U), 4U);
	EXPECT_EQ(restored->getMapDepth(), original.getMapDepth());
	EXPECT_DOUBLE_EQ(restored->getCellSize(restored->getMapDepth() - 1U).getValue(), 1.0);
	const TerrainCell* restoredCell = restored->getCell(targetCellPosition);
	ASSERT_NE(restoredCell, nullptr);
	EXPECT_EQ(restoredCell->getPatchApplicator().getCellObstacle().getPatchPriority(), 53U);
	EXPECT_TRUE(restoredCell->getPatchApplicator().getCellObstacle().isObstacle());

	std::vector<std::pair<size_t, MoistureSource*>> appliedMoisture;
	std::vector<std::vector<std::pair<size_t, ResourceSource*>>> appliedResource;
	restored->deserializeSources(appliedMoisture, appliedResource);
	std::vector<ResourceSpecies*> existingResourceSpecies;
	std::vector<AnimalSpecies*> existingAnimalSpecies;
	restored->deserializeSpecies(existingResourceSpecies, existingAnimalSpecies);
}

TYPED_TEST(SerializationRoundTripTests, PreservesGenerationValues)
{
	for (const unsigned int value : {0U, 1U, std::numeric_limits<unsigned int>::max()}) {
		const Generation original(value);
		const Generation restored = serialization_test::roundTrip<TypeParam>(original);
		EXPECT_EQ(restored.getValue(), value);
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesLinearDecayBehavior)
{
	const nlohmann::json config{{"decayOverTime", 0.125}};
	LinealDecay original(config);
	LinealDecay restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_DOUBLE_EQ(restored.apply(PreciseDouble(2.5)).getValue(), 2.375);

	Decay* originalDecay = &original;
	Decay* restoredDecay = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDecay, restoredDecay);
	const std::unique_ptr<Decay> restoredDecayOwner(restoredDecay);
	ASSERT_NE(restoredDecayOwner, nullptr);
	const auto* restoredLinealDecay =
		dynamic_cast<const LinealDecay*>(restoredDecayOwner.get());
	ASSERT_NE(restoredLinealDecay, nullptr);
	EXPECT_DOUBLE_EQ(
		restoredLinealDecay->apply(PreciseDouble(2.5)).getValue(), 2.375);
}

TYPED_TEST(SerializationRoundTripTests, PreservesNonDecayBehavior)
{
	NonDecay original;
	NonDecay restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	const PreciseDouble value(-3.75);
	EXPECT_DOUBLE_EQ(restored.apply(value).getValue(), value.getValue());

	Decay* originalDecay = &original;
	Decay* restoredDecay = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDecay, restoredDecay);
	const std::unique_ptr<Decay> restoredDecayOwner(restoredDecay);
	ASSERT_NE(restoredDecayOwner, nullptr);
	const auto* restoredNonDecay =
		dynamic_cast<const NonDecay*>(restoredDecayOwner.get());
	ASSERT_NE(restoredNonDecay, nullptr);
	EXPECT_DOUBLE_EQ(restoredNonDecay->apply(value).getValue(), value.getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesNonDynamicsPolymorphically)
{
	NonDynamics original;
	Dynamics* originalDynamics = &original;
	Dynamics* restoredDynamics = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDynamics, restoredDynamics);
	const std::unique_ptr<Dynamics> restoredOwner(restoredDynamics);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<NonDynamics*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_DOUBLE_EQ(restored->getInitialValue().getValue(), 0.0);
	EXPECT_DOUBLE_EQ(restored->getValue(PreciseDouble(2.5)).getValue(), 0.0);
	EXPECT_EQ(restored->showInfo(""), "- Type = Non Dynamics");
}

TYPED_TEST(SerializationRoundTripTests, PreservesCycleDynamicsValuesAndPosition)
{
	const nlohmann::json config{{"cycle", {1.25, -2.0, 3.75}}};
	CycleDynamics original(config);
	original.update();
	original.update();

	CycleDynamics restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	ASSERT_EQ(restored.getCycle().size(), 3U);
	EXPECT_DOUBLE_EQ(restored.getCycle()[0].getValue(), 1.25);
	EXPECT_DOUBLE_EQ(restored.getCycle()[1].getValue(), -2.0);
	EXPECT_DOUBLE_EQ(restored.getCycle()[2].getValue(), 3.75);
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(0.0)).getValue(), 3.75);

	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(0.0)).getValue(), 1.25);
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(0.0)).getValue(), -2.0);
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(0.0)).getValue(), 3.75);
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(0.0)).getValue(), 1.25);

	NonMassBasedDynamics* originalDynamics = &original;
	NonMassBasedDynamics* restoredDynamics = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDynamics, restoredDynamics);
	const std::unique_ptr<NonMassBasedDynamics> restoredDynamicsOwner(restoredDynamics);
	ASSERT_NE(restoredDynamicsOwner, nullptr);
	const auto* restoredCycle =
		dynamic_cast<const CycleDynamics*>(restoredDynamicsOwner.get());
	ASSERT_NE(restoredCycle, nullptr);
	EXPECT_DOUBLE_EQ(restoredCycle->getValue(PreciseDouble(0.0)).getValue(), 3.75);
	restoredDynamicsOwner->update();
	EXPECT_DOUBLE_EQ(restoredDynamicsOwner->getValue(PreciseDouble(0.0)).getValue(), 1.25);
	restoredDynamicsOwner->update();
	EXPECT_DOUBLE_EQ(restoredDynamicsOwner->getValue(PreciseDouble(0.0)).getValue(), -2.0);
	restoredDynamicsOwner->update();
	EXPECT_DOUBLE_EQ(restoredDynamicsOwner->getValue(PreciseDouble(0.0)).getValue(), 3.75);
}

TYPED_TEST(SerializationRoundTripTests, PreservesResourceSpeciesGrowth)
{
	const nlohmann::json config{
		{"conversionToWetMass", 2.5},
		{"cellMass", 3.75},
		{"minRH", 0.125},
		{"maxRH", 0.875}};
	ResourceSpeciesGrowth original(config);
	ResourceSpeciesGrowth restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getNumberOfInstars(), 1U);
	EXPECT_EQ(restored.getLastInstar().getValue(), original.getLastInstar().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getConversionToWetMass(Instar(1)).getValue(),
		2.5);
	EXPECT_DOUBLE_EQ(restored.getCellMass().getValue().getValue(), 3.75);
	EXPECT_DOUBLE_EQ(restored.getMinRH().getValue(), 0.125);
	EXPECT_DOUBLE_EQ(restored.getMaxRH().getValue(), 0.875);

	SpeciesGrowth* originalGrowth = &original;
	SpeciesGrowth* restoredGrowth = nullptr;
	serialization_test::roundTrip<TypeParam>(originalGrowth, restoredGrowth);
	const std::unique_ptr<SpeciesGrowth> restoredGrowthOwner(restoredGrowth);
	ASSERT_NE(restoredGrowthOwner, nullptr);
	const auto* restoredResourceGrowth =
		dynamic_cast<const ResourceSpeciesGrowth*>(restoredGrowthOwner.get());
	ASSERT_NE(restoredResourceGrowth, nullptr);
	EXPECT_EQ(restoredResourceGrowth->getNumberOfInstars(), 1U);
	EXPECT_EQ(
		restoredResourceGrowth->getLastInstar().getValue(),
		original.getLastInstar().getValue());
	EXPECT_DOUBLE_EQ(
		restoredResourceGrowth->getConversionToWetMass(Instar(1)).getValue(),
		2.5);
	EXPECT_DOUBLE_EQ(
		restoredResourceGrowth->getCellMass().getValue().getValue(), 3.75);
	EXPECT_DOUBLE_EQ(restoredResourceGrowth->getMinRH().getValue(), 0.125);
	EXPECT_DOUBLE_EQ(restoredResourceGrowth->getMaxRH().getValue(), 0.875);
}

TYPED_TEST(SerializationRoundTripTests, PreservesResourceSpeciesPolymorphically)
{
	const nlohmann::json config{
		{"name", "Test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies original(
		SpeciesId(42), ResourceSpecies::ResourceID(173), config);
	original.setExtinguished(true);
	Species* originalSpecies = &original;
	Species* restoredSpecies = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSpecies, restoredSpecies);
	const std::unique_ptr<Species> restoredOwner(restoredSpecies);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<ResourceSpecies*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getId().getValue(), 42U);
	EXPECT_EQ(restored->getResourceSpeciesId().getValue(), 173U);
	EXPECT_EQ(restored->getScientificName(), "Test resource");
	EXPECT_EQ(restored->getType(), SpeciesType::Resource);
	EXPECT_FALSE(restored->isMobile());
	EXPECT_TRUE(restored->isExtinguished());
	EXPECT_EQ(
		restored->getGrowthBuildingBlock().getNumberOfInstars(),
		1U);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock()
			.getConversionToWetMass(Instar(1)).getValue(),
		2.5);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getCellMass().getValue().getValue(),
		3.75);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getMinRH().getValue(),
		0.125);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getMaxRH().getValue(),
		0.875);
}

TYPED_TEST(SerializationRoundTripTests, PreservesResourceSourcePolymorphically)
{
	const nlohmann::json speciesConfig{
		{"name", "Test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies species(
		SpeciesId(42), ResourceSpecies::ResourceID(173), speciesConfig);
	ResourceSource original(&species);
	PathSource* originalSource = &original;
	PathSource* restoredSource = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSource, restoredSource);
	const std::unique_ptr<PathSource> restoredOwner(restoredSource);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<ResourceSource*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getType(), PathSource::Type::Resource);
	EXPECT_EQ(restored->getResourceSpeciesId().getValue(), 173U);
	EXPECT_DOUBLE_EQ(
		restored->getResourceMaximumCapacity().getValue().getValue(), 0.0);
	EXPECT_DOUBLE_EQ(
		restored->getEdibleFractionOfMaxCarryingCapacity().getValue(), 1.0);
	EXPECT_DOUBLE_EQ(
		restored->getMinimumEdibleBiomass().getValue().getValue(), 0.0);
	EXPECT_FALSE(restored->getPatchSpread());
	EXPECT_DOUBLE_EQ(restored->getGrowthDynamics().getInitialValue().getValue(), 0.0);
	EXPECT_EQ(restored->showInfo(), original.showInfo());
}

TYPED_TEST(SerializationRoundTripTests, PreservesConfiguredResourceSourceGrowth)
{
	const nlohmann::json speciesConfig{
		{"name", "Test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies species(
		SpeciesId(42), ResourceSpecies::ResourceID(173), speciesConfig);
	const nlohmann::json sourceConfig{
		{"resourceMaximumCapacityDensity", 5.0},
		{"edibleFractionOfMaxCarryingCapacity", 0.75},
		{"patchSpread", true},
		{"growthDynamics", {
			{"dynamicsType", "GrowthRate"},
			{"growthRateParams", {
				{"initialValue", 0.2},
				{"variableIntrinsicRateOfIncrease", false},
				{"rMaxScale", 0.5}}}}}};
	ResourceSource original(
		sourceConfig,
		&species,
		PreciseDouble(2.0),
		PreciseDouble(1.0),
		PreciseDouble(2.0));
	PathSource* originalSource = &original;
	PathSource* restoredSource = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSource, restoredSource);
	const std::unique_ptr<PathSource> restoredOwner(restoredSource);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<ResourceSource*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	const auto* growthDynamics =
		dynamic_cast<const GrowthRateDynamics*>(&restored->getGrowthDynamics());
	ASSERT_NE(growthDynamics, nullptr);

	EXPECT_DOUBLE_EQ(
		restored->getResourceMaximumCapacity().getValue().getValue(),
		10.0);
	EXPECT_DOUBLE_EQ(
		restored->getEdibleFractionOfMaxCarryingCapacity().getValue(),
		0.75);
	EXPECT_DOUBLE_EQ(
		restored->getMinimumEdibleBiomass().getValue().getValue(),
		2.5);
	EXPECT_TRUE(restored->getPatchSpread());
	EXPECT_DOUBLE_EQ(growthDynamics->getInitialValue().getValue(), 0.4);
	EXPECT_DOUBLE_EQ(
		growthDynamics->getValue(
			PreciseDouble(2.0),
			false,
			WetMass(PreciseDouble(100.0)),
			PreciseDouble(1.0),
			Temperature(PreciseDouble(20.0)),
			PreciseDouble(0.5),
			PreciseDouble(0.25),
			PreciseDouble(0.75)).getValue(),
		2.8);
}

TYPED_TEST(SerializationRoundTripTests, PreservesMoistureSourceDynamicsPolymorphically)
{
	const nlohmann::json config{
		{"temperatureDynamics", {{"cycle", {10.0, 15.0, 20.0}}}},
		{"relativeHumidityDynamics", {
			{"dynamicsType", "Cycle"},
			{"cycleParams", {{"cycle", {0.2, 0.5, 0.8}}}}}},
		{"maximumResourceCapacityDensity", 12.5},
		{"inEnemyFreeSpace", true},
		{"inCompetitorFreeSpace", false}};
	MoistureSource original(config, PreciseDouble(1.0));
	original.update();
	original.update();
	PathSource* originalSource = &original;
	PathSource* restoredSource = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSource, restoredSource);
	const std::unique_ptr<PathSource> restoredOwner(restoredSource);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<MoistureSource*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getType(), PathSource::Type::Moisture);
	EXPECT_TRUE(restored->isInEnemyFreeSpace());
	EXPECT_FALSE(restored->isInCompetitorFreeSpace());
	EXPECT_DOUBLE_EQ(
		restored->getMaximumResourceCapacityDensity().getValue().getValue(),
		12.5);
	EXPECT_DOUBLE_EQ(restored->getTemperature().getTemperatureCelsius().getValue(), 20.0);
	EXPECT_DOUBLE_EQ(restored->getMoisture().getValue(), 0.8);

	original.update();
	restored->update();
	EXPECT_DOUBLE_EQ(
		restored->getTemperature().getTemperatureCelsius().getValue(),
		original.getTemperature().getTemperatureCelsius().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getMoisture().getValue(),
		original.getMoisture().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getTemperature().getTemperatureCelsius().getValue(),
		10.0);
	EXPECT_DOUBLE_EQ(restored->getMoisture().getValue(), 0.2);
}

TYPED_TEST(SerializationRoundTripTests, PreservesGrowthRateDynamicsCapacity)
{
	const nlohmann::json config{
		{"initialValue", 0.2},
		{"variableIntrinsicRateOfIncrease", false},
		{"rMaxScale", 0.5}};
	const GrowthRateDynamics original(
		config,
		PreciseDouble(1.0),
		WetMass(PreciseDouble(3.0)),
		PreciseDouble(2.0),
		WetMass(PreciseDouble(10.0)));

	GrowthRateDynamics restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_DOUBLE_EQ(restored.getInitialValue().getValue(), 0.4);
	EXPECT_DOUBLE_EQ(
		restored.getValue(
			PreciseDouble(2.0), false, WetMass(PreciseDouble(100.0)),
			PreciseDouble(1.0), Temperature(PreciseDouble(20.0)),
			PreciseDouble(0.5), PreciseDouble(0.25), PreciseDouble(0.75))
			.getValue(),
		2.8);
}

TYPED_TEST(SerializationRoundTripTests, PreservesGrowthRateDynamicsPolymorphically)
{
	const nlohmann::json config{
		{"initialValue", 0.2},
		{"variableIntrinsicRateOfIncrease", false},
		{"rMaxScale", 0.5}};
	GrowthRateDynamics original(
		config,
		PreciseDouble(1.0),
		WetMass(PreciseDouble(3.0)),
		PreciseDouble(2.0),
		WetMass(PreciseDouble(10.0)));
	Dynamics* originalDynamics = &original;
	Dynamics* restoredDynamics = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDynamics, restoredDynamics);
	const std::unique_ptr<Dynamics> restoredOwner(restoredDynamics);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const GrowthRateDynamics*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_DOUBLE_EQ(restored->getInitialValue().getValue(), 0.4);
	EXPECT_DOUBLE_EQ(
		restored->getValue(
			PreciseDouble(2.0),
			false,
			WetMass(PreciseDouble(100.0)),
			PreciseDouble(1.0),
			Temperature(PreciseDouble(20.0)),
			PreciseDouble(0.5),
			PreciseDouble(0.25),
			PreciseDouble(0.75)).getValue(),
		2.8);
}

TYPED_TEST(SerializationRoundTripTests, PreservesThermalGrowthRateDynamicsPolymorphically)
{
	const nlohmann::json config{
		{"initialValue", 0.2},
		{"variableIntrinsicRateOfIncrease", true},
		{"rMaxScale", 0.5},
		{"temperature", {
			{"temperatureOptimal", 18.0382542662839},
			{"energyDecay", 5.0634623491188},
			{"activationEnergy", 0.926875107406761},
			{"temperatureRef", 10.0}}}};
	GrowthRateDynamics original(
		config,
		PreciseDouble(1.0),
		WetMass(PreciseDouble(3.0)),
		PreciseDouble(2.0),
		WetMass(PreciseDouble(10.0)));
	const auto getGrowthValue = [](const GrowthRateDynamics& dynamics, const double temperature) {
		return dynamics.getValue(
			PreciseDouble(2.0),
			false,
			WetMass(PreciseDouble(100.0)),
			PreciseDouble(1.0),
			Temperature(PreciseDouble(temperature)),
			PreciseDouble(0.5),
			PreciseDouble(0.2),
			PreciseDouble(0.8)).getValue();
	};
	const std::array<double, 3> expectedValues{
		getGrowthValue(original, 10.0),
		getGrowthValue(original, 18.0),
		getGrowthValue(original, 30.0)};
	EXPECT_NE(expectedValues[0], expectedValues[1]);

	Dynamics* originalDynamics = &original;
	Dynamics* restoredDynamics = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDynamics, restoredDynamics);
	const std::unique_ptr<Dynamics> restoredOwner(restoredDynamics);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const GrowthRateDynamics*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	EXPECT_DOUBLE_EQ(restored->getInitialValue().getValue(), 0.4);
	EXPECT_DOUBLE_EQ(getGrowthValue(*restored, 10.0), expectedValues[0]);
	EXPECT_DOUBLE_EQ(getGrowthValue(*restored, 18.0), expectedValues[1]);
	EXPECT_DOUBLE_EQ(getGrowthValue(*restored, 30.0), expectedValues[2]);
}

TYPED_TEST(SerializationRoundTripTests, PreservesEdibleGrowthMassesAndInstar)
{
	const nlohmann::json growthConfig{
		{"conversionToWetMass", 2.5},
		{"cellMass", 3.75},
		{"minRH", 0.125},
		{"maxRH", 0.875}};
	ResourceSpeciesGrowth speciesGrowth(growthConfig);
	EdibleGrowth original(&speciesGrowth, Instar(1));
	original.setCurrentTotalWetMass(WetMass(PreciseDouble(7.5)));

	EdibleGrowth restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getInstar().getValue(), 0U);
	EXPECT_DOUBLE_EQ(
		restored.getCurrentTotalDryMass().getValue().getValue(),
		original.getCurrentTotalDryMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getCurrentTotalWetMass().getValue().getValue(),
		original.getCurrentTotalWetMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getCurrentTotalDryMass().getValue().getValue(),
		3.0);

	restored.setSpeciesGrowth(&speciesGrowth);
	EXPECT_DOUBLE_EQ(
		restored.calculateWetMass(DryMass(PreciseDouble(2.0)))
			.getValue().getValue(),
		5.0);
	restored.setCurrentTotalWetMass(WetMass(PreciseDouble(12.5)));
	EXPECT_DOUBLE_EQ(
		restored.getCurrentTotalDryMass().getValue().getValue(),
		5.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPulseDynamicsCountdownAndPolymorphicDecay)
{
	const nlohmann::json config{
		{"daysBetweenPulsesRange", {{"min", 1.0}, {"max", 1.0}}},
		{"pulsePeakValueRange", {{"min", 5.0}, {"max", 5.0}}},
		{"decay", {
			{"decayType", "Lineal"},
			{"linealDecayParams", {{"decayOverTime", 0.5}}}}}};
	PulseDynamics original(config, PreciseDouble(0.25));
	original.update();
	NonMassBasedDynamics* originalDynamics = &original;
	NonMassBasedDynamics* restoredDynamics = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDynamics, restoredDynamics);
	const std::unique_ptr<NonMassBasedDynamics> restoredDynamicsOwner(restoredDynamics);
	ASSERT_NE(restoredDynamicsOwner, nullptr);
	const auto* restoredPulse =
		dynamic_cast<const PulseDynamics*>(restoredDynamicsOwner.get());
	ASSERT_NE(restoredPulse, nullptr);
	EXPECT_DOUBLE_EQ(restoredPulse->getValue(PreciseDouble(2.0)).getValue(), 1.5);
	for (unsigned int step = 0; step < 3U; ++step) {
		restoredDynamicsOwner->update();
		EXPECT_DOUBLE_EQ(
			restoredDynamicsOwner->getValue(PreciseDouble(2.0)).getValue(),
			1.5);
	}
	restoredDynamicsOwner->update();
	EXPECT_DOUBLE_EQ(
		restoredDynamicsOwner->getValue(PreciseDouble(2.0)).getValue(),
		5.0);

	PulseDynamics restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(2.0)).getValue(), 1.5);

	restored.update();
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(2.0)).getValue(), 1.5);
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(2.0)).getValue(), 1.5);
	restored.update();
	EXPECT_DOUBLE_EQ(restored.getValue(PreciseDouble(2.0)).getValue(), 5.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesLinearIndividualGrowthModel)
{
	LinearIndividualGrowthModel original;
	original.adjust(
		PreciseDouble(0.5),
		Length(PreciseDouble(10.0)),
		Day(PreciseDouble(20.0)),
		Length(PreciseDouble(1.25)));

	LinearIndividualGrowthModel restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getType(), IndividualGrowthModel::Type::Linear);
	EXPECT_DOUBLE_EQ(restored.getLengthAtBirth().getValue().getValue(), 1.25);
	EXPECT_DOUBLE_EQ(
		restored.calculateLength(Day(PreciseDouble(2.5)), PreciseDouble(0.5))
			.getValue().getValue(),
		2.5);

	IndividualGrowthModel* originalModel = &original;
	IndividualGrowthModel* restoredModel = nullptr;
	serialization_test::roundTrip<TypeParam>(originalModel, restoredModel);
	const std::unique_ptr<IndividualGrowthModel> restoredOwner(restoredModel);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restoredLinearModel =
		dynamic_cast<const LinearIndividualGrowthModel*>(restoredOwner.get());
	ASSERT_NE(restoredLinearModel, nullptr);
	EXPECT_EQ(restoredLinearModel->getType(), IndividualGrowthModel::Type::Linear);
	EXPECT_DOUBLE_EQ(
		restoredLinearModel->calculateLength(
			Day(PreciseDouble(0.0)), PreciseDouble(0.5)).getValue().getValue(),
		1.25);
	EXPECT_DOUBLE_EQ(
		restoredLinearModel->calculateLength(
			Day(PreciseDouble(2.5)), PreciseDouble(0.5)).getValue().getValue(),
		2.5);
	EXPECT_DOUBLE_EQ(
		restoredLinearModel->calculateLength(
			Day(PreciseDouble(20.0)), PreciseDouble(0.5)).getValue().getValue(),
		11.25);
}

TYPED_TEST(SerializationRoundTripTests, PreservesAlleleValueAndOrder)
{
	Allele original(3U);
	original.modifyValue(PreciseDouble(2.0));

	Allele restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), original.getValue().getValue());
	EXPECT_EQ(restored.getAlphabeticOrder(), 3U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesExponentialIndividualGrowthModel)
{
	ExponentialIndividualGrowthModel original;
	original.adjust(
		PreciseDouble(0.2),
		Length(PreciseDouble(10.0)),
		Day(PreciseDouble(20.0)),
		Length(PreciseDouble(1.0)));
	const double expectedLength = original
		.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
		.getValue().getValue();

	ExponentialIndividualGrowthModel restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getType(), IndividualGrowthModel::Type::Exponential);
	EXPECT_DOUBLE_EQ(restored.getA().getValue(), original.getA().getValue());
	EXPECT_DOUBLE_EQ(restored.getB().getValue(), original.getB().getValue());
	EXPECT_DOUBLE_EQ(
		restored.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
			.getValue().getValue(),
		expectedLength);

	IndividualGrowthModel* originalModel = &original;
	IndividualGrowthModel* restoredModel = nullptr;
	serialization_test::roundTrip<TypeParam>(originalModel, restoredModel);
	const std::unique_ptr<IndividualGrowthModel> restoredOwner(restoredModel);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restoredExponentialModel =
		dynamic_cast<const ExponentialIndividualGrowthModel*>(restoredOwner.get());
	ASSERT_NE(restoredExponentialModel, nullptr);
	EXPECT_EQ(
		restoredExponentialModel->getType(),
		IndividualGrowthModel::Type::Exponential);
	EXPECT_DOUBLE_EQ(
		restoredExponentialModel->calculateLength(
			Day(PreciseDouble(5.0)), PreciseDouble(0.2)).getValue().getValue(),
		expectedLength);
}

TYPED_TEST(SerializationRoundTripTests, PreservesLogisticIndividualGrowthModel)
{
	LogisticIndividualGrowthModel original;
	original.adjust(
		PreciseDouble(0.2),
		Length(PreciseDouble(10.0)),
		Day(PreciseDouble(20.0)),
		Length(PreciseDouble(1.0)));
	const double expectedLength = original
		.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
		.getValue().getValue();

	LogisticIndividualGrowthModel restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getType(), IndividualGrowthModel::Type::Logistic);
	EXPECT_DOUBLE_EQ(restored.getLinf().getValue(), original.getLinf().getValue());
	EXPECT_DOUBLE_EQ(restored.getXmid().getValue(), original.getXmid().getValue());
	EXPECT_DOUBLE_EQ(
		restored.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
			.getValue().getValue(),
		expectedLength);

	IndividualGrowthModel* originalModel = &original;
	IndividualGrowthModel* restoredModel = nullptr;
	serialization_test::roundTrip<TypeParam>(originalModel, restoredModel);
	const std::unique_ptr<IndividualGrowthModel> restoredOwner(restoredModel);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restoredLogisticModel =
		dynamic_cast<const LogisticIndividualGrowthModel*>(restoredOwner.get());
	ASSERT_NE(restoredLogisticModel, nullptr);
	EXPECT_EQ(restoredLogisticModel->getType(), IndividualGrowthModel::Type::Logistic);
	EXPECT_DOUBLE_EQ(
		restoredLogisticModel->calculateLength(
			Day(PreciseDouble(5.0)), PreciseDouble(0.2)).getValue().getValue(),
		expectedLength);
}

TYPED_TEST(SerializationRoundTripTests, PreservesLogistic4PIndividualGrowthModel)
{
	Logistic4PIndividualGrowthModel original(PreciseDouble(0.5));
	original.adjust(
		PreciseDouble(0.2),
		Length(PreciseDouble(10.0)),
		Day(PreciseDouble(20.0)),
		Length(PreciseDouble(1.0)));
	const double expectedLength = original
		.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
		.getValue().getValue();

	Logistic4PIndividualGrowthModel restored(PreciseDouble(0.5));
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getType(), IndividualGrowthModel::Type::Logistic4P);
	EXPECT_DOUBLE_EQ(restored.getA().getValue(), original.getA().getValue());
	EXPECT_DOUBLE_EQ(restored.getB().getValue(), original.getB().getValue());
	EXPECT_DOUBLE_EQ(restored.getXmid().getValue(), original.getXmid().getValue());
	EXPECT_DOUBLE_EQ(
		restored.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
			.getValue().getValue(),
		expectedLength);

	IndividualGrowthModel* originalModel = &original;
	IndividualGrowthModel* restoredModel = nullptr;
	serialization_test::roundTrip<TypeParam>(originalModel, restoredModel);
	const std::unique_ptr<IndividualGrowthModel> restoredOwner(restoredModel);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restoredLogistic4PModel =
		dynamic_cast<const Logistic4PIndividualGrowthModel*>(restoredOwner.get());
	ASSERT_NE(restoredLogistic4PModel, nullptr);
	EXPECT_EQ(
		restoredLogistic4PModel->getType(),
		IndividualGrowthModel::Type::Logistic4P);
	EXPECT_DOUBLE_EQ(
		restoredLogistic4PModel->calculateLength(
			Day(PreciseDouble(5.0)), PreciseDouble(0.2)).getValue().getValue(),
		expectedLength);
}

TYPED_TEST(SerializationRoundTripTests, PreservesVonBertalanffyIndividualGrowthModel)
{
	VonBertalanffyIndividualGrowthModel original;
	original.adjust(
		PreciseDouble(0.2),
		Length(PreciseDouble(10.0)),
		Day(PreciseDouble(20.0)),
		Length(PreciseDouble(1.0)));
	const double expectedLength = original
		.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
		.getValue().getValue();

	VonBertalanffyIndividualGrowthModel restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getType(), IndividualGrowthModel::Type::VonBertalanffy);
	EXPECT_DOUBLE_EQ(restored.getLinf().getValue(), original.getLinf().getValue());
	EXPECT_DOUBLE_EQ(restored.getT0().getValue(), original.getT0().getValue());
	EXPECT_DOUBLE_EQ(
		restored.calculateLength(Day(PreciseDouble(5.0)), PreciseDouble(0.2))
			.getValue().getValue(),
		expectedLength);

	IndividualGrowthModel* originalModel = &original;
	IndividualGrowthModel* restoredModel = nullptr;
	serialization_test::roundTrip<TypeParam>(originalModel, restoredModel);
	const std::unique_ptr<IndividualGrowthModel> restoredOwner(restoredModel);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restoredVonBertalanffyModel =
		dynamic_cast<const VonBertalanffyIndividualGrowthModel*>(restoredOwner.get());
	ASSERT_NE(restoredVonBertalanffyModel, nullptr);
	EXPECT_EQ(
		restoredVonBertalanffyModel->getType(),
		IndividualGrowthModel::Type::VonBertalanffy);
	EXPECT_DOUBLE_EQ(
		restoredVonBertalanffyModel->calculateLength(
			Day(PreciseDouble(5.0)), PreciseDouble(0.2)).getValue().getValue(),
		expectedLength);
}

TYPED_TEST(SerializationRoundTripTests, PreservesLocusAllelesAndBounds)
{
	const Locus original(4U);
	Locus restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	ASSERT_EQ(restored.getAlleles().size(), original.getAlleles().size());
	for (size_t index = 0; index < original.getAlleles().size(); ++index) {
		EXPECT_DOUBLE_EQ(
			restored.getAlleles()[index].getValue().getValue(),
			original.getAlleles()[index].getValue().getValue());
		EXPECT_EQ(
			restored.getAlleles()[index].getAlphabeticOrder(),
			original.getAlleles()[index].getAlphabeticOrder());
	}
	EXPECT_DOUBLE_EQ(
		restored.getMinAlleleValue().getValue(),
		original.getMinAlleleValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getMaxAlleleValue().getValue(),
		original.getMaxAlleleValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesChromosomeAllelePointers)
{
	std::vector<Allele> sourceAlleles;
	sourceAlleles.reserve(3);
	for (const unsigned int order : {2U, 5U, 8U}) {
		sourceAlleles.emplace_back(order);
	}

	Chromosome original;
	for (const Allele& allele : sourceAlleles) {
		original.pushAllele(&allele);
	}

	Chromosome restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	std::vector<std::unique_ptr<const Allele>> restoredAlleles;
	for (size_t index = 0; index < restored.size(); ++index) {
		restoredAlleles.emplace_back(restored.getAllele(index));
	}
	ASSERT_EQ(restored.size(), sourceAlleles.size());

	for (size_t index = 0; index < sourceAlleles.size(); ++index) {
		const Allele* const restoredAllele = restoredAlleles[index].get();
		EXPECT_DOUBLE_EQ(
			restoredAllele->getValue().getValue(),
			sourceAlleles[index].getValue().getValue());
		EXPECT_EQ(
			restoredAllele->getAlphabeticOrder(),
			sourceAlleles[index].getAlphabeticOrder());
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesGenomeHomologousChromosomes)
{
	std::vector<std::vector<Locus>> lociPerTrait(1);
	lociPerTrait[0].emplace_back(4U);
	lociPerTrait[0].emplace_back(4U);
	const std::vector<size_t> chromosomePositions{0U, 1U};
	Genome original(lociPerTrait, chromosomePositions, 1U, 2U, 0U);
	std::set<const Allele*> restoredAllelePointers;
	std::vector<std::unique_ptr<const Allele>> restoredAlleles;
	Genome restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	const auto& restoredChromosomes = restored.getHomologousChromosomes();
	for (const auto& homologousPair : restoredChromosomes) {
		for (const Chromosome* chromosome : {homologousPair.first, homologousPair.second}) {
			if (chromosome == nullptr) {
				continue;
			}
			for (size_t locus = 0; locus < chromosome->size(); ++locus) {
				const Allele* allele = chromosome->getAllele(locus);
				if (allele != nullptr && restoredAllelePointers.insert(allele).second) {
					restoredAlleles.emplace_back(allele);
				}
			}
		}
	}

	const auto& originalChromosomes = original.getHomologousChromosomes();
	ASSERT_EQ(restoredChromosomes.size(), originalChromosomes.size());
	for (size_t chromosome = 0; chromosome < originalChromosomes.size(); ++chromosome) {
		for (size_t homolog = 0; homolog < 2; ++homolog) {
			const Chromosome* source = homolog == 0
				? originalChromosomes[chromosome].first
				: originalChromosomes[chromosome].second;
			const Chromosome* result = homolog == 0
				? restoredChromosomes[chromosome].first
				: restoredChromosomes[chromosome].second;
			ASSERT_NE(source, nullptr);
			ASSERT_NE(result, nullptr);
			ASSERT_EQ(result->size(), source->size());
			for (size_t locus = 0; locus < source->size(); ++locus) {
				EXPECT_DOUBLE_EQ(
					result->getAllele(locus)->getValue().getValue(),
					source->getAllele(locus)->getValue().getValue());
				EXPECT_EQ(
					result->getAllele(locus)->getAlphabeticOrder(),
					source->getAllele(locus)->getAlphabeticOrder());
			}
		}
	}
}

TYPED_TEST(SerializationRoundTripTests, PreservesPreyState)
{
	Prey original(
		SpeciesId(42),
		Instar(3),
		DryMass(PreciseDouble(6.75)),
		Day(PreciseDouble(3.0)),
		PreciseDouble(0.25));
	original.decreaseFoodMass(DryMass(PreciseDouble(1.25)));

	Prey restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getId().getValue(), original.getId().getValue());
	EXPECT_EQ(restored.getInstar().getValue(), original.getInstar().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getInitialDryMass().getValue().getValue(),
		original.getInitialDryMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getHandlingTime().getValue().getValue(),
		original.getHandlingTime().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getFoodDryMass().getValue().getValue(),
		original.getFoodDryMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getFoodDryMassPerTimeStep().getValue().getValue(),
		original.getFoodDryMassPerTimeStep().getValue().getValue());
	EXPECT_EQ(restored.isThereLeftoverFood(), original.isThereLeftoverFood());

	const DryMass additionalFoodConsumed(PreciseDouble(0.5));
	restored.decreaseFoodMass(additionalFoodConsumed);
	original.decreaseFoodMass(additionalFoodConsumed);
	EXPECT_DOUBLE_EQ(
		restored.getFoodDryMass().getValue().getValue(),
		original.getFoodDryMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getFoodDryMassPerTimeStep().getValue().getValue(),
		original.getFoodDryMassPerTimeStep().getValue().getValue());
	EXPECT_EQ(restored.isThereLeftoverFood(), original.isThereLeftoverFood());
}

TYPED_TEST(SerializationRoundTripTests, PreservesExhaustedPreyState)
{
	Prey original(
		SpeciesId(27),
		Instar(2),
		DryMass(PreciseDouble(1.5)),
		Day(PreciseDouble(2.0)),
		PreciseDouble(0.5));
	original.decreaseFoodMass(DryMass(PreciseDouble(1.5)));
	ASSERT_FALSE(original.isThereLeftoverFood());

	Prey restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getId().getValue(), 27U);
	EXPECT_EQ(restored.getInstar().getValue(), 1U);
	EXPECT_DOUBLE_EQ(restored.getFoodDryMass().getValue().getValue(), 0.0);
	EXPECT_DOUBLE_EQ(
		restored.getFoodDryMassPerTimeStep().getValue().getValue(),
		original.getFoodDryMassPerTimeStep().getValue().getValue());
	EXPECT_FALSE(restored.isThereLeftoverFood());
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesGrowthState)
{
	const nlohmann::json config{
		{"femaleWetMass", 10.0},
		{"eggDryMass", {
			{"eggDryMassFromEquation", false},
			{"equationParameters", {{"coefficient", 0.0}, {"scale", 0.0}}},
			{"value", 0.1}}},
		{"growthModel", {
			{"defaultAtTempFromLab", {{"model", "Linear"}, {"A", 0.0}}},
			{"temperature", {{"dependent", false}, {"growthModelThermalChanges", nlohmann::json::array()}}}}},
		{"instarFirstReproduction", 2},
		{"ageVector", {1.5, 2.5, 3.5}},
		{"maxPlasticityKVonBertalanffy", 0.3},
		{"minPlasticityKVonBertalanffy", 0.1},
		{"coefficientForMassAforMature", 0.02},
		{"scaleForMassBforMature", 2.5},
		{"coefficientForMassA", 0.01},
		{"scaleForMassB", 2.0},
		{"betaScaleTank", 1.2},
		{"excessInvestInSize", 0.4},
		{"eggsPerBatch", {
			{"eggsPerBatchFromEquation", false},
			{"equationParameters", {
				{"interceptForEggBatchFromEquation", 0.0},
				{"slopeForEggBatchFromEquation", 0.0}}},
			{"value", 7.0}}},
		{"capitalBreeding", {
			{"enabled", false},
			{"capitalBreedingParams", {
				{"timeOfReproEventDuringCapitalBreeding", 0.0},
				{"numberOfCapitalBreeds", 0}}}}},
		{"assignedForMolt", 0.25},
		{"habitatShift", {3}},
		{"habitatShiftFactor", 12.0},
		{"moltingAgeThreshold", 1.25}};
	const Temperature labTemperature(PreciseDouble(20.0));
	AnimalSpeciesGrowth original(
		config,
		3U,
		std::vector<double>{2.0, 2.5, 3.0},
		labTemperature,
		PreciseDouble(0.25));

	AnimalSpeciesGrowth restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getNumberOfInstars(), original.getNumberOfInstars());
	EXPECT_EQ(restored.getLastInstar().getValue(), original.getLastInstar().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getConversionToWetMass(Instar(2)).getValue(),
		original.getConversionToWetMass(Instar(2)).getValue());
	EXPECT_DOUBLE_EQ(
		restored.getFemaleWetMass().getValue().getValue(),
		original.getFemaleWetMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getEggDryMass().getValue().getValue(),
		original.getEggDryMass().getValue().getValue());
	EXPECT_EQ(restored.getActualGrowthModel(labTemperature, labTemperature).first, IndividualGrowthModel::Type::Linear);
	EXPECT_EQ(restored.hasIndeterminateGrowth(), original.hasIndeterminateGrowth());
	EXPECT_EQ(restored.getInstarFirstReproduction().getValue(), original.getInstarFirstReproduction().getValue());
	EXPECT_EQ(restored.getMatureInstarsRange().size(), original.getMatureInstarsRange().size());
	EXPECT_DOUBLE_EQ(
		restored.getInstarDevTime(Instar(2)).getValue().getValue(),
		original.getInstarDevTime(Instar(2)).getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getMaxPlasticityKVonBertalanffy().getValue(),
		original.getMaxPlasticityKVonBertalanffy().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getMinPlasticityKVonBertalanffy().getValue(),
		original.getMinPlasticityKVonBertalanffy().getValue());
	EXPECT_DOUBLE_EQ(restored.getEggsPerBatch().getValue(), original.getEggsPerBatch().getValue());
	EXPECT_FALSE(restored.hasCapitalBreeding());
	EXPECT_EQ(restored.getTimeOfReproEventDuringCapitalBreeding().getValue(), 0U);
	EXPECT_DOUBLE_EQ(restored.getAssignedForMolt().getValue(), original.getAssignedForMolt().getValue());
	EXPECT_TRUE(restored.habitatShiftOccurs(Instar(3)));
	EXPECT_FALSE(restored.habitatShiftOccurs(Instar(2)));
	EXPECT_DOUBLE_EQ(restored.getHabitatShiftFactor().getValue(), 12.0);
	EXPECT_DOUBLE_EQ(restored.getMoltingAgeThreshold().getValue(), 1.25);

	const DryMass sampleMass(PreciseDouble(5.0));
	EXPECT_DOUBLE_EQ(
		restored.calculateEggsPerBatch(sampleMass).getValue(),
		original.calculateEggsPerBatch(sampleMass).getValue());
	const Length restoredLength = restored.calculateDryLength(sampleMass, false);
	const Length originalLength = original.calculateDryLength(sampleMass, false);
	EXPECT_DOUBLE_EQ(
		restoredLength.getValue().getValue(),
		originalLength.getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.calculateDryMass(restoredLength, false).getValue().getValue(),
		original.calculateDryMass(originalLength, false).getValue().getValue());
	const auto restoredMassElements =
		restored.decomposeMassElements(sampleMass, PreciseDouble(0.4));
	const auto originalMassElements =
		original.decomposeMassElements(sampleMass, PreciseDouble(0.4));
	EXPECT_DOUBLE_EQ(
		restoredMassElements.first.getValue().getValue(),
		originalMassElements.first.getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restoredMassElements.second.getValue().getValue(),
		originalMassElements.second.getValue().getValue());

	auto capitalBreedingConfig = config;
	capitalBreedingConfig["capitalBreeding"]["enabled"] = true;
	capitalBreedingConfig["capitalBreeding"]["capitalBreedingParams"] = {
		{"timeOfReproEventDuringCapitalBreeding", 8.0},
		{"numberOfCapitalBreeds", 3}};
	capitalBreedingConfig["eggDryMass"]["eggDryMassFromEquation"] = true;
	capitalBreedingConfig["eggDryMass"]["equationParameters"] = {
		{"coefficient", 0.002}, {"scale", 1.0}};
	capitalBreedingConfig["eggsPerBatch"]["eggsPerBatchFromEquation"] = true;
	capitalBreedingConfig["eggsPerBatch"]["equationParameters"] = {
		{"interceptForEggBatchFromEquation", 1.5},
		{"slopeForEggBatchFromEquation", 0.75}};
	AnimalSpeciesGrowth capitalBreedingOriginal(
		capitalBreedingConfig,
		3U,
		std::vector<double>{2.0, 2.5, 3.0},
		labTemperature,
		PreciseDouble(0.25));
	AnimalSpeciesGrowth capitalBreedingRestored;
	serialization_test::roundTrip<TypeParam>(
		capitalBreedingOriginal, capitalBreedingRestored);
	EXPECT_TRUE(capitalBreedingRestored.hasCapitalBreeding());
	EXPECT_EQ(
		capitalBreedingRestored.getTimeOfReproEventDuringCapitalBreeding()
			.getValue(),
		32U);
	EXPECT_EQ(capitalBreedingRestored.getNumberOfCapitalBreeds(), 3U);
	EXPECT_TRUE(capitalBreedingRestored.getEggsPerBatchFromEquation());
	EXPECT_DOUBLE_EQ(
		capitalBreedingRestored.calculateEggsPerBatch(
			DryMass(PreciseDouble(2.0))).getValue(),
		4.5);
	EXPECT_DOUBLE_EQ(
		capitalBreedingRestored.getEggDryMass().getValue().getValue(),
		capitalBreedingOriginal.getEggDryMass().getValue().getValue());

	SpeciesGrowth* originalGrowth = &original;
	SpeciesGrowth* restoredGrowth = nullptr;
	serialization_test::roundTrip<TypeParam>(originalGrowth, restoredGrowth);
	const std::unique_ptr<SpeciesGrowth> restoredGrowthOwner(restoredGrowth);
	ASSERT_NE(restoredGrowthOwner, nullptr);
	const auto* restoredAnimalGrowth =
		dynamic_cast<const AnimalSpeciesGrowth*>(restoredGrowthOwner.get());
	ASSERT_NE(restoredAnimalGrowth, nullptr);
	EXPECT_DOUBLE_EQ(
		restoredAnimalGrowth->getFemaleWetMass().getValue().getValue(),
		original.getFemaleWetMass().getValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesGrowthThermalModelChanges)
{
	const nlohmann::json config{
		{"femaleWetMass", 10.0},
		{"eggDryMass", {
			{"eggDryMassFromEquation", false},
			{"equationParameters", {{"coefficient", 0.0}, {"scale", 0.0}}},
			{"value", 0.1}}},
		{"growthModel", {
			{"defaultAtTempFromLab", {{"model", "Linear"}, {"A", 0.0}}},
			{"temperature", {
				{"dependent", true},
				{"growthModelThermalChanges", nlohmann::json::array({
					{{"temperature", 15.0}, {"model", "Logistic4P"}, {"A", 0.25}},
					{{"temperature", 25.0}, {"model", "VonBertalanffy"}, {"A", 0.75}}})}}}}},
		{"instarFirstReproduction", 2},
		{"ageVector", {1.5, 2.5, 3.5}},
		{"maxPlasticityKVonBertalanffy", 0.3},
		{"minPlasticityKVonBertalanffy", 0.1},
		{"coefficientForMassAforMature", 0.02},
		{"scaleForMassBforMature", 2.5},
		{"coefficientForMassA", 0.01},
		{"scaleForMassB", 2.0},
		{"betaScaleTank", 1.2},
		{"excessInvestInSize", 0.4},
		{"eggsPerBatch", {
			{"eggsPerBatchFromEquation", false},
			{"equationParameters", {
				{"interceptForEggBatchFromEquation", 0.0},
				{"slopeForEggBatchFromEquation", 0.0}}},
			{"value", 7.0}}},
		{"capitalBreeding", {
			{"enabled", false},
			{"capitalBreedingParams", {
				{"timeOfReproEventDuringCapitalBreeding", 0.0},
				{"numberOfCapitalBreeds", 0}}}}},
		{"assignedForMolt", 0.25},
		{"habitatShift", {3}},
		{"habitatShiftFactor", 12.0},
		{"moltingAgeThreshold", 1.25}};
	const Temperature labTemperature(PreciseDouble(20.0));
	const AnimalSpeciesGrowth original(
		config,
		3U,
		std::vector<double>{2.0, 2.5, 3.0},
		labTemperature,
		PreciseDouble(0.25));
	AnimalSpeciesGrowth restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	const auto lowerTemperatureModel = restored.getActualGrowthModel(
		Temperature(PreciseDouble(10.0)), labTemperature);
	EXPECT_EQ(lowerTemperatureModel.first, IndividualGrowthModel::Type::Logistic4P);
	EXPECT_DOUBLE_EQ(lowerTemperatureModel.second.getValue(), 0.25);
	const auto upperTemperatureModel = restored.getActualGrowthModel(
		Temperature(PreciseDouble(30.0)), labTemperature);
	EXPECT_EQ(upperTemperatureModel.first, IndividualGrowthModel::Type::VonBertalanffy);
	EXPECT_DOUBLE_EQ(upperTemperatureModel.second.getValue(), 0.75);
}

TYPED_TEST(SerializationRoundTripTests, PreservesSpeciesLevelTraitState)
{
	const SpeciesLevelTrait original(nlohmann::json{{"value", 3.25}});
	SpeciesLevelTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_FALSE(restored.isNull());
	EXPECT_EQ(restored.getType(), TraitDefinitionSection::Type::SpeciesLevel);
	EXPECT_DOUBLE_EQ(restored.getValue().getValue(), 3.25);
	EXPECT_DOUBLE_EQ(restored.getMinTraitRestrictedRange().getValue(), 3.25);
	EXPECT_DOUBLE_EQ(restored.getMaxTraitRestrictedRange().getValue(), 3.25);

	const SpeciesLevelTrait nullOriginal(nlohmann::json{{"value", nullptr}});
	SpeciesLevelTrait nullRestored;
	serialization_test::roundTrip<TypeParam>(nullOriginal, nullRestored);
	EXPECT_TRUE(nullRestored.isNull());
	EXPECT_DOUBLE_EQ(nullRestored.getValue().getValue(), 0.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesSpeciesLevelTraitPolymorphically)
{
	SpeciesLevelTrait original(nlohmann::json{{"value", 2.75}});
	TraitDefinitionSection* originalDefinition = &original;
	TraitDefinitionSection* restoredDefinition = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDefinition, restoredDefinition);
	const std::unique_ptr<TraitDefinitionSection> restoredOwner(restoredDefinition);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const SpeciesLevelTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getType(), TraitDefinitionSection::Type::SpeciesLevel);
	EXPECT_FALSE(restored->isNull());
	EXPECT_DOUBLE_EQ(restored->getValue().getValue(), 2.75);
	EXPECT_DOUBLE_EQ(restored->getMinTraitRestrictedRange().getValue(), 2.75);
	EXPECT_DOUBLE_EQ(restored->getMaxTraitRestrictedRange().getValue(), 2.75);
}

TYPED_TEST(SerializationRoundTripTests, PreservesNullSpeciesLevelTraitPolymorphically)
{
	SpeciesLevelTrait original(nlohmann::json{{"value", nullptr}});
	TraitDefinitionSection* originalDefinition = &original;
	TraitDefinitionSection* restoredDefinition = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDefinition, restoredDefinition);
	const std::unique_ptr<TraitDefinitionSection> restoredOwner(restoredDefinition);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const SpeciesLevelTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getType(), TraitDefinitionSection::Type::SpeciesLevel);
	EXPECT_TRUE(restored->isNull());
	EXPECT_DOUBLE_EQ(restored->getValue().getValue(), 0.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesBaseTraitDefinition)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 3.5}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait original(
		individualLevelTraits, BaseTraitType::eggDevTime, config, {});
	BaseTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_TRUE(restored.canBeNegative());
	EXPECT_FALSE(restored.isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored.getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 3.5);

	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredTraitOwner(restoredTrait);
	ASSERT_NE(restoredTraitOwner, nullptr);
	const auto* restoredBaseTrait =
		dynamic_cast<const BaseTrait*>(restoredTraitOwner.get());
	ASSERT_NE(restoredBaseTrait, nullptr);
	EXPECT_FALSE(restoredBaseTrait->isThermallyDependent());
	const auto* polymorphicValue =
		dynamic_cast<const SpeciesLevelTrait*>(restoredBaseTrait->getValue());
	ASSERT_NE(polymorphicValue, nullptr);
	EXPECT_DOUBLE_EQ(polymorphicValue->getValue().getValue(), 3.5);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPreferencesTraitDefinition)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 0.75}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	PreferencesTrait original(
		individualLevelTraits,
		PreferencesTraitType::experienceInfluenceWithEdibles,
		config,
		{});
	PreferencesTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_FALSE(restored.canBeNegative());
	EXPECT_FALSE(restored.isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored.getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 0.75);

	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredTraitOwner(restoredTrait);
	ASSERT_NE(restoredTraitOwner, nullptr);
	const auto* restoredPreferencesTrait =
		dynamic_cast<const PreferencesTrait*>(restoredTraitOwner.get());
	ASSERT_NE(restoredPreferencesTrait, nullptr);
	EXPECT_FALSE(restoredPreferencesTrait->canBeNegative());
	const auto* polymorphicValue = dynamic_cast<const SpeciesLevelTrait*>(
		restoredPreferencesTrait->getValue());
	ASSERT_NE(polymorphicValue, nullptr);
	EXPECT_DOUBLE_EQ(polymorphicValue->getValue().getValue(), 0.75);
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellValueTraitDefinition)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 0.625}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	CellValueTrait original(
		individualLevelTraits,
		CellValueTraitType::cellEvaluationBiomass,
		config,
		{});
	CellValueTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_FALSE(restored.canBeNegative());
	EXPECT_FALSE(restored.isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored.getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 0.625);

	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredTraitOwner(restoredTrait);
	ASSERT_NE(restoredTraitOwner, nullptr);
	const auto* restoredCellValueTrait =
		dynamic_cast<const CellValueTrait*>(restoredTraitOwner.get());
	ASSERT_NE(restoredCellValueTrait, nullptr);
	EXPECT_FALSE(restoredCellValueTrait->canBeNegative());
	const auto* polymorphicValue = dynamic_cast<const SpeciesLevelTrait*>(
		restoredCellValueTrait->getValue());
	ASSERT_NE(polymorphicValue, nullptr);
	EXPECT_DOUBLE_EQ(polymorphicValue->getValue().getValue(), 0.625);
}

TYPED_TEST(SerializationRoundTripTests, PreservesProbabilityDensityFunctionTraitPolymorphically)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 1.25}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	ProbabilityDensityFunctionTrait original(
		individualLevelTraits,
		ProbabilityDensityFunctionTraitType::muForPDF,
		config,
		{});
	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredOwner(restoredTrait);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored =
		dynamic_cast<ProbabilityDensityFunctionTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_FALSE(restored->canBeNegative());
	EXPECT_FALSE(restored->isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored->getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 1.25);
}

TYPED_TEST(SerializationRoundTripTests, PreservesEdibilityValueWeightTraitPolymorphically)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 0.875}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	EdibilityValueWeightTrait original(
		individualLevelTraits,
		EdibilityValueWeightType::Pp,
		config,
		{});
	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredOwner(restoredTrait);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored =
		dynamic_cast<EdibilityValueWeightTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_FALSE(restored->canBeNegative());
	EXPECT_FALSE(restored->isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored->getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 0.875);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPredationProbabilityWeightTraitPolymorphically)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 1.125}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	PredationProbabilityWeightTrait original(
		individualLevelTraits,
		PredationProbabilityWeightType::Preach,
		config,
		{});
	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredOwner(restoredTrait);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored =
		dynamic_cast<PredationProbabilityWeightTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_FALSE(restored->canBeNegative());
	EXPECT_FALSE(restored->isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored->getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 1.125);
}

TYPED_TEST(SerializationRoundTripTests, PreservesEscapeProbabilityWeightTraitPolymorphically)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 0.9375}}},
		{"temperature", {{"dependent", false}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	EscapeProbabilityWeightTrait original(
		individualLevelTraits,
		EscapeProbabilityWeightType::Pvelocity,
		config,
		{});
	Trait* originalTrait = &original;
	Trait* restoredTrait = nullptr;
	serialization_test::roundTrip<TypeParam>(originalTrait, restoredTrait);
	const std::unique_ptr<Trait> restoredOwner(restoredTrait);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored =
		dynamic_cast<EscapeProbabilityWeightTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_FALSE(restored->canBeNegative());
	EXPECT_FALSE(restored->isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored->getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 0.9375);
}

TYPED_TEST(SerializationRoundTripTests, PreservesThermallyDependentBaseTrait)
{
	const auto speciesLevelParameter = [](const double value) {
		return nlohmann::json{
			{"definitionType", "SpeciesLevel"},
			{"speciesLevelParams", {{"value", value}}}};
	};
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 1.5}}},
		{"temperature", {
			{"dependent", true},
			{"activationEnergy", speciesLevelParameter(0.926875107406761)},
			{"energyDecay", speciesLevelParameter(5.0634623491188)},
			{"temperatureOptimal", speciesLevelParameter(18.0382542662839)},
			{"temperatureRef", speciesLevelParameter(10.0)}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait original(
		individualLevelTraits, BaseTraitType::growth, config, {});
	BaseTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_FALSE(restored.canBeNegative());
	ASSERT_TRUE(restored.isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored.getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 1.5);

	const Genome genome;
	const auto originalVariant = original.getTemperatureSection()
		->generateIndividualTraitTemperatureSection(
			PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	const auto restoredVariant = restored.getTemperatureSection()
		->generateIndividualTraitTemperatureSection(
			PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	fmt::memory_buffer originalState;
	fmt::memory_buffer restoredState;
	std::get<PawarIndividualTraitTemperatureSection>(originalVariant)
		.formatTraitDirect(originalState);
	std::get<PawarIndividualTraitTemperatureSection>(restoredVariant)
		.formatTraitDirect(restoredState);
	EXPECT_EQ(
		std::string(originalState.data(), originalState.size()),
		std::string(restoredState.data(), restoredState.size()));
}

TYPED_TEST(SerializationRoundTripTests, PreservesBaseTraitTemperatureSizeRule)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 2.0}}},
		{"temperature", {
			{"dependent", true},
			{"tempSizeRuleVector", nlohmann::json::array({
				{{"temperature", 10.0}, {"dryMass", 1.0}},
				{{"temperature", 20.0}, {"dryMass", 4.0}}})}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait original(
		individualLevelTraits,
		BaseTraitType::lengthAtMaturation,
		config,
		{});
	BaseTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_TRUE(restored.isThermallyDependent());
	const auto* restoredValue =
		dynamic_cast<const SpeciesLevelTrait*>(restored.getValue());
	ASSERT_NE(restoredValue, nullptr);
	EXPECT_DOUBLE_EQ(restoredValue->getValue().getValue(), 2.0);
	const auto* restoredSection = dynamic_cast<const TempSizeRuleTraitTemperatureSection*>(
		restored.getTemperatureSection());
	ASSERT_NE(restoredSection, nullptr);
	const auto& rules = restoredSection->getTempSizeRuleVector();
	ASSERT_EQ(rules.size(), 2U);
	auto rule = rules.begin();
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 10.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 1.0);
	++rule;
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 20.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 4.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesIndividualTraitValues)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 3.5}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait trait(
		individualLevelTraits, BaseTraitType::energy_tank, config, {});
	const Genome genome;
	const IndividualTrait original(
		&trait, genome, 1U, 1U, {}, {}, Temperature(PreciseDouble(20.0)),
		PreciseDouble(1.0), PreciseDouble(1.0), Temperature(PreciseDouble(20.0)));

	IndividualTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_DOUBLE_EQ(restored.getConstitutiveValue().getValue(), 3.5);
	EXPECT_DOUBLE_EQ(restored.getPhenotypicValue().getValue(), 3.5);
}

TYPED_TEST(SerializationRoundTripTests, PreservesThermallyAdjustedIndividualTrait)
{
	const auto speciesLevelParameter = [](const double value) {
		return nlohmann::json{
			{"definitionType", "SpeciesLevel"},
			{"speciesLevelParams", {{"value", value}}}};
	};
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 1.5}}},
		{"temperature", {
			{"dependent", true},
			{"activationEnergy", speciesLevelParameter(0.926875107406761)},
			{"energyDecay", speciesLevelParameter(5.0634623491188)},
			{"temperatureOptimal", speciesLevelParameter(18.0382542662839)},
			{"temperatureRef", speciesLevelParameter(10.0)}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait trait(
		individualLevelTraits, BaseTraitType::growth, config, {});
	const Genome genome;
	IndividualTrait original(
		&trait, genome, 1U, 1U, {}, {}, Temperature(PreciseDouble(18.0)),
		PreciseDouble(1.0), PreciseDouble(1.0), Temperature(PreciseDouble(10.0)));
	const double initialPhenotypicValue = original.getPhenotypicValue().getValue();

	IndividualTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_DOUBLE_EQ(
		restored.getPhenotypicValue().getValue(), initialPhenotypicValue);

#ifdef DEBUG
	restored.deserializeDebugVariables();
#endif
	restored.setTrait(&trait);
	const Temperature newTemperature(PreciseDouble(24.0));
	const TimeStep timeStep(1U);
	original.tune(
		newTemperature, timeStep, PreciseDouble(1.0), PreciseDouble(1.0),
		Temperature(PreciseDouble(10.0)));
	restored.tune(
		newTemperature, timeStep, PreciseDouble(1.0), PreciseDouble(1.0),
		Temperature(PreciseDouble(10.0)));
	EXPECT_DOUBLE_EQ(
		restored.getPhenotypicValue().getValue(),
		original.getPhenotypicValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesTempSizeRuleIndividualTraitBehavior)
{
	const nlohmann::json config{
		{"definitionType", "SpeciesLevel"},
		{"speciesLevelParams", {{"value", 2.0}}},
		{"temperature", {
			{"dependent", true},
			{"tempSizeRuleVector", nlohmann::json::array({
				{{"temperature", 10.0}, {"dryMass", 1.0}},
				{{"temperature", 20.0}, {"dryMass", 4.0}},
				{{"temperature", 30.0}, {"dryMass", 9.0}}})}}}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	BaseTrait trait(
		individualLevelTraits,
		BaseTraitType::lengthAtMaturation,
		config,
		{});
	const Genome genome;
	const PreciseDouble coefficientForMassA(1.0);
	const PreciseDouble scaleForMassB(2.0);
	const Temperature labTemperature(PreciseDouble(20.0));
	IndividualTrait original(
		&trait,
		genome,
		1U,
		1U,
		{},
		{},
		labTemperature,
		coefficientForMassA,
		scaleForMassB,
		labTemperature);
	IndividualTrait restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_DOUBLE_EQ(
		restored.getPhenotypicValue().getValue(),
		original.getPhenotypicValue().getValue());
#ifdef DEBUG
	restored.deserializeDebugVariables();
#endif
	restored.setTrait(&trait);
	const Temperature newTemperature(PreciseDouble(25.0));
	const TimeStep timeStep(1U);
	original.tune(
		newTemperature,
		timeStep,
		coefficientForMassA,
		scaleForMassB,
		labTemperature);
	restored.tune(
		newTemperature,
		timeStep,
		coefficientForMassA,
		scaleForMassB,
		labTemperature);

	EXPECT_NE(
		original.getPhenotypicValue().getValue(),
		original.getConstitutiveValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getPhenotypicValue().getValue(),
		original.getPhenotypicValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesIndividualLevelTraitRangesPolymorphically)
{
	const nlohmann::json config{
		{"ranges", {{"min", -2.0}, {"max", 4.0}}},
		{"restrictValue", 0.25},
		{"limits", {{"min", 0.1}, {"max", 0.2}}}};
	IndividualLevelTrait original(config, 3U, "trait", "base", "speed");
	TraitDefinitionSection* originalDefinition = &original;
	TraitDefinitionSection* restoredDefinition = nullptr;
	serialization_test::roundTrip<TypeParam>(originalDefinition, restoredDefinition);
	const std::unique_ptr<TraitDefinitionSection> restoredOwner(restoredDefinition);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const IndividualLevelTrait*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getType(), TraitDefinitionSection::Type::IndividualLevel);
	EXPECT_EQ(restored->getOrder(), 3U);
	EXPECT_DOUBLE_EQ(restored->getMinTraitRange().getValue(), -2.0);
	EXPECT_DOUBLE_EQ(restored->getMaxTraitRange().getValue(), 4.0);
	EXPECT_DOUBLE_EQ(restored->getMinTraitRestrictedRange().getValue(), -1.25);
	EXPECT_DOUBLE_EQ(restored->getMaxTraitRestrictedRange().getValue(), 3.25);
	EXPECT_DOUBLE_EQ(restored->getMinTraitLimit().getValue(), -1.8);
	EXPECT_DOUBLE_EQ(restored->getMaxTraitLimit().getValue(), 4.8);
	EXPECT_EQ(restored->getFileName(), "trait");
	EXPECT_EQ(restored->getTraitStr(), "base");
	EXPECT_EQ(restored->getElementStr(), "speed");
}

TYPED_TEST(SerializationRoundTripTests, PreservesTemperatureSizeRule)
{
	const nlohmann::json config{
		{"tempSizeRuleVector", nlohmann::json::array({
			{{"temperature", 10.0}, {"dryMass", 0.125}},
			{{"temperature", 20.0}, {"dryMass", 0.375}}})}};
	const TempSizeRuleTraitTemperatureSection original(config);
	TempSizeRuleTraitTemperatureSection restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	const auto& rules = restored.getTempSizeRuleVector();
	ASSERT_EQ(rules.size(), 2U);
	auto rule = rules.begin();
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 10.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 0.125);
	++rule;
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 20.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 0.375);
}

TYPED_TEST(SerializationRoundTripTests, PreservesTemperatureSizeRulePolymorphically)
{
	const nlohmann::json config{
		{"tempSizeRuleVector", nlohmann::json::array({
			{{"temperature", 10.0}, {"dryMass", 0.125}},
			{{"temperature", 20.0}, {"dryMass", 0.375}}})}};
	TempSizeRuleTraitTemperatureSection original(config);
	TraitTemperatureSection* originalSection = &original;
	TraitTemperatureSection* restoredSection = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSection, restoredSection);
	const std::unique_ptr<TraitTemperatureSection> restoredOwner(restoredSection);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const TempSizeRuleTraitTemperatureSection*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	const auto& rules = restored->getTempSizeRuleVector();
	ASSERT_EQ(rules.size(), 2U);
	auto rule = rules.begin();
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 10.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 0.125);
	++rule;
	EXPECT_DOUBLE_EQ(rule->first.getTemperatureCelsius().getValue(), 20.0);
	EXPECT_DOUBLE_EQ(rule->second.getValue().getValue(), 0.375);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPawarIndividualTemperatureState)
{
	CustomIndexedVector<PawarElement, PreciseDouble> elements(4U, PreciseDouble(0.0));
	elements[PawarElement::activationEnergy] = PreciseDouble(0.926875107406761);
	elements[PawarElement::energyDecay] = PreciseDouble(5.0634623491188);
	elements[PawarElement::temperatureOptimal] = PreciseDouble(18.0382542662839);
	elements[PawarElement::temperatureRef] = PreciseDouble(10.0);
	const PawarIndividualTraitTemperatureSection original(
		elements, PreciseDouble(1.5), false, true);
	PawarIndividualTraitTemperatureSection restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	fmt::memory_buffer originalState;
	fmt::memory_buffer restoredState;
	original.formatTraitDirect(originalState);
	restored.formatTraitDirect(restoredState);
	EXPECT_EQ(
		std::string(originalState.data(), originalState.size()),
		std::string(restoredState.data(), restoredState.size()));
}

TYPED_TEST(SerializationRoundTripTests, PreservesNoTemperatureIndividualTraitVariant)
{
	const IndividualTraitTemperatureSectionVariant original =
		IndividualTraitTemperatureSectionNone{};
	const auto restored = serialization_test::roundTrip<TypeParam>(original);

	ASSERT_EQ(restored.index(), 0U);
	EXPECT_TRUE(std::holds_alternative<IndividualTraitTemperatureSectionNone>(restored));
}

TYPED_TEST(SerializationRoundTripTests, PreservesPawarIndividualTraitVariant)
{
	CustomIndexedVector<PawarElement, PreciseDouble> elements(4U, PreciseDouble(0.0));
	elements[PawarElement::activationEnergy] = PreciseDouble(0.926875107406761);
	elements[PawarElement::energyDecay] = PreciseDouble(5.0634623491188);
	elements[PawarElement::temperatureOptimal] = PreciseDouble(18.0382542662839);
	elements[PawarElement::temperatureRef] = PreciseDouble(10.0);
	const PawarIndividualTraitTemperatureSection originalPawar(
		elements, PreciseDouble(1.5), false, true);
	const IndividualTraitTemperatureSectionVariant original = originalPawar;
	const auto restored = serialization_test::roundTrip<TypeParam>(original);

	ASSERT_EQ(restored.index(), 1U);
	ASSERT_TRUE(std::holds_alternative<PawarIndividualTraitTemperatureSection>(restored));
	fmt::memory_buffer originalState;
	fmt::memory_buffer restoredState;
	originalPawar.formatTraitDirect(originalState);
	std::get<PawarIndividualTraitTemperatureSection>(restored)
		.formatTraitDirect(restoredState);
	EXPECT_EQ(
		std::string(originalState.data(), originalState.size()),
		std::string(restoredState.data(), restoredState.size()));
}

TYPED_TEST(SerializationRoundTripTests, PreservesTempSizeRuleIndividualTraitVariant)
{
	const nlohmann::json config{
		{"tempSizeRuleVector", nlohmann::json::array({
			{{"temperature", 10.0}, {"dryMass", 1.0}},
			{{"temperature", 20.0}, {"dryMass", 4.0}},
			{{"temperature", 30.0}, {"dryMass", 9.0}}})}};
	const TempSizeRuleTraitTemperatureSection traitSection(config);
	const TempSizeRuleIndividualTraitTemperatureSection originalIndividual(
		&traitSection);
	const IndividualTraitTemperatureSectionVariant original = originalIndividual;
	auto restored = serialization_test::roundTrip<TypeParam>(original);

	ASSERT_EQ(restored.index(), 2U);
	auto& restoredIndividual =
		std::get<TempSizeRuleIndividualTraitTemperatureSection>(restored);
	restoredIndividual.setTraitTemperatureSection(&traitSection);
	const Temperature temperature(PreciseDouble(25.0));
	const Temperature labTemperature(PreciseDouble(20.0));
	EXPECT_DOUBLE_EQ(
		restoredIndividual.applyTemperatureDependency(
			temperature,
			PreciseDouble(2.0),
			PreciseDouble(1.0),
			PreciseDouble(2.0),
			labTemperature).getValue(),
		originalIndividual.applyTemperatureDependency(
			temperature,
			PreciseDouble(2.0),
			PreciseDouble(1.0),
			PreciseDouble(2.0),
			labTemperature).getValue());
}

TEST(SerializationDeserializationTests, RebindsPawarIndividualLevelTraits)
{
	const nlohmann::json individualLevelParameter{
		{"definitionType", "IndividualLevel"},
		{"individualLevelParams", {
			{"ranges", {{"min", 1.0}, {"max", 10.0}}},
			{"restrictValue", 0.2},
			{"limits", {{"min", 0.1}, {"max", 0.1}}}}}};
	const std::array<std::string, 4> elementNames{
		"activationEnergy", "energyDecay", "temperatureOptimal", "temperatureRef"};
	nlohmann::json config = nlohmann::json::object();
	std::vector<nlohmann::json> traitOrder;
	for (const std::string& elementName : elementNames) {
		config[elementName] = individualLevelParameter;
		traitOrder.push_back({{"trait", "trait"}, {"element", elementName}});
	}

	std::vector<IndividualLevelTrait*> registeredTraits;
	PawarTraitTemperatureSection traitSection(
		registeredTraits, config, traitOrder, false, true, "trait", "trait");
	ASSERT_EQ(registeredTraits.size(), elementNames.size());

	std::vector<IndividualLevelTrait*> reboundTraits;
	traitSection.deserializeIndividualLevelTraits(reboundTraits);
	ASSERT_EQ(reboundTraits.size(), registeredTraits.size());
	for (std::size_t i = 0; i < registeredTraits.size(); ++i) {
		EXPECT_EQ(reboundTraits[i], registeredTraits[i]);
		EXPECT_EQ(reboundTraits[i]->getOrder(), i);
	}
}

TEST(SerializationDeserializationTests, TempSizeRuleHasNoIndividualLevelTraitsToRebind)
{
	const nlohmann::json config{
		{"tempSizeRuleVector", nlohmann::json::array({
			{{"temperature", 10.0}, {"dryMass", 1.0}}})}};
	TempSizeRuleTraitTemperatureSection traitSection(config);
	std::vector<IndividualLevelTrait*> reboundTraits;

	traitSection.deserializeIndividualLevelTraits(reboundTraits);

	EXPECT_TRUE(reboundTraits.empty());
}

TEST(SerializationDeserializationTests, BranchCellResourceDoesNotBindSourcesDirectly)
{
	BranchCellResource branchResource;
	std::vector<std::pair<size_t, ResourceSource*>> appliedResources{{1U, nullptr}};

	EXPECT_NO_THROW(branchResource.deserializeCellResource(appliedResources));
	EXPECT_EQ(appliedResources.size(), 1U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesPawarTraitTemperatureSection)
{
	const auto speciesLevelParameter = [](const double value) {
		return nlohmann::json{
			{"definitionType", "SpeciesLevel"},
			{"speciesLevelParams", {{"value", value}}}};
	};
	const nlohmann::json config{
		{"activationEnergy", speciesLevelParameter(0.926875107406761)},
		{"energyDecay", speciesLevelParameter(5.0634623491188)},
		{"temperatureOptimal", speciesLevelParameter(18.0382542662839)},
		{"temperatureRef", speciesLevelParameter(10.0)}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	PawarTraitTemperatureSection original(
		individualLevelTraits, config, {}, false, true, "trait", "trait");
	PawarTraitTemperatureSection restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_FALSE(restored.isInverse());
	EXPECT_TRUE(restored.isStrictlyPositive());

	const Genome genome;
	const auto originalVariant = original.generateIndividualTraitTemperatureSection(
		PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	const auto restoredVariant = restored.generateIndividualTraitTemperatureSection(
		PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	fmt::memory_buffer originalState;
	fmt::memory_buffer restoredState;
	std::get<PawarIndividualTraitTemperatureSection>(originalVariant)
		.formatTraitDirect(originalState);
	std::get<PawarIndividualTraitTemperatureSection>(restoredVariant)
		.formatTraitDirect(restoredState);
	EXPECT_EQ(
		std::string(originalState.data(), originalState.size()),
		std::string(restoredState.data(), restoredState.size()));
}

TYPED_TEST(SerializationRoundTripTests, PreservesPawarTraitTemperatureSectionPolymorphically)
{
	const auto speciesLevelParameter = [](const double value) {
		return nlohmann::json{
			{"definitionType", "SpeciesLevel"},
			{"speciesLevelParams", {{"value", value}}}};
	};
	const nlohmann::json config{
		{"activationEnergy", speciesLevelParameter(0.926875107406761)},
		{"energyDecay", speciesLevelParameter(5.0634623491188)},
		{"temperatureOptimal", speciesLevelParameter(18.0382542662839)},
		{"temperatureRef", speciesLevelParameter(10.0)}};
	std::vector<IndividualLevelTrait*> individualLevelTraits;
	PawarTraitTemperatureSection original(
		individualLevelTraits, config, {}, false, true, "trait", "trait");
	TraitTemperatureSection* originalSection = &original;
	TraitTemperatureSection* restoredSection = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSection, restoredSection);
	const std::unique_ptr<TraitTemperatureSection> restoredOwner(restoredSection);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const PawarTraitTemperatureSection*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	EXPECT_FALSE(restored->isInverse());
	EXPECT_TRUE(restored->isStrictlyPositive());

	const Genome genome;
	const auto originalVariant = original.generateIndividualTraitTemperatureSection(
		PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	const auto restoredVariant = restored->generateIndividualTraitTemperatureSection(
		PreciseDouble(1.5), genome, 1U, 1U, {}, {});
	fmt::memory_buffer originalState;
	fmt::memory_buffer restoredState;
	std::get<PawarIndividualTraitTemperatureSection>(originalVariant)
		.formatTraitDirect(originalState);
	std::get<PawarIndividualTraitTemperatureSection>(restoredVariant)
		.formatTraitDirect(restoredState);
	EXPECT_EQ(
		std::string(originalState.data(), originalState.size()),
		std::string(restoredState.data(), restoredState.size()));
}

TYPED_TEST(SerializationRoundTripTests, PreservesSensoryModelBehavior)
{
	const SensoryModel original(nlohmann::json{{"beta", 2.5}});
	SensoryModel restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	const PreciseDouble maximumDistance(10.0);
	EXPECT_DOUBLE_EQ(
		restored.calculateProbability(PreciseDouble(0.0), maximumDistance).getValue(),
		1.0);
	EXPECT_DOUBLE_EQ(
		restored.calculateProbability(PreciseDouble(-1.0), maximumDistance).getValue(),
		1.0);
	EXPECT_DOUBLE_EQ(
		restored.calculateProbability(maximumDistance, maximumDistance).getValue(),
		0.0);
	EXPECT_DOUBLE_EQ(
		restored.calculateProbability(PreciseDouble(4.0), maximumDistance).getValue(),
		original.calculateProbability(PreciseDouble(4.0), maximumDistance).getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellObstacleState)
{
	CellObstacle original;
	original.applySource(23U, true);

	CellObstacle restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	EXPECT_EQ(restored.getPatchPriority(), 23U);
	EXPECT_TRUE(restored.isObstacle());
	EXPECT_TRUE(restored.isFullObstacle());
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellObstaclePolymorphically)
{
	CellObstacle original;
	original.applySource(23U, true);

	CellObstacleInterface* originalObstacle = &original;
	CellObstacleInterface* restoredObstacle = nullptr;
	serialization_test::roundTrip<TypeParam>(originalObstacle, restoredObstacle);
	const std::unique_ptr<CellObstacleInterface> restoredOwner(restoredObstacle);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored = dynamic_cast<const CellObstacle*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getPatchPriority(), 23U);
	EXPECT_TRUE(restored->isObstacle());
	EXPECT_TRUE(restored->isFullObstacle());
}

TYPED_TEST(SerializationRoundTripTests, PreservesNonObstacleCellObstacleState)
{
	const CellObstacle original(23U);
	CellObstacle restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getPatchPriority(), 23U);
	EXPECT_FALSE(restored.isObstacle());
	EXPECT_FALSE(restored.isFullObstacle());
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellHabitatDomainPatchPriority)
{
	const CellHabitatDomain original(41U);
	CellHabitatDomain restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getPatchPriority(), 41U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellHabitatDomainPolymorphically)
{
	CellHabitatDomain original(41U);
	CellHabitatDomainInterface* originalHabitatDomain = &original;
	CellHabitatDomainInterface* restoredHabitatDomain = nullptr;
	serialization_test::roundTrip<TypeParam>(originalHabitatDomain, restoredHabitatDomain);
	const std::unique_ptr<CellHabitatDomainInterface> restoredOwner(restoredHabitatDomain);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const CellHabitatDomain*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getPatchPriority(), 41U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellMoistureCapacity)
{
	const nlohmann::json sourceConfig{
		{"temperatureDynamics", {{"cycle", {10.0, 15.0, 20.0}}}},
		{"relativeHumidityDynamics", {
			{"dynamicsType", "Cycle"},
			{"cycleParams", {{"cycle", {0.2, 0.5, 0.8}}}}}},
		{"maximumResourceCapacityDensity", 12.5},
		{"inEnemyFreeSpace", true},
		{"inCompetitorFreeSpace", false}};
	MoistureSource source(sourceConfig, PreciseDouble(1.0));

	CellMoisture original;
	original.applySource(&source, 19U, PreciseDouble(2.0));
	CellMoisture restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	std::vector<std::pair<size_t, MoistureSource*>> appliedMoisture{{19U, &source}};
	restored.deserializeCellMoisture(appliedMoisture, nullptr);

	EXPECT_EQ(restored.getPatchPriority(), 19U);
	EXPECT_EQ(restored.getMoistureSource(), &source);
	EXPECT_DOUBLE_EQ(
		restored.getTotalMaximumResourceCapacity().getValue().getValue(),
		original.getTotalMaximumResourceCapacity().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored.getTemperature().getTemperatureCelsius().getValue(),
		source.getTemperature().getTemperatureCelsius().getValue());
	EXPECT_DOUBLE_EQ(restored.getMoisture().getValue(), source.getMoisture().getValue());
	EXPECT_TRUE(restored.isInEnemyFreeSpace());
	EXPECT_FALSE(restored.isInCompetitorFreeSpace());
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellMoisturePolymorphically)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	CellMoisture original;
	original.applySource(&source, 19U, PreciseDouble(2.0));

	CellMoistureInterface* originalMoisture = &original;
	CellMoistureInterface* restoredMoisture = nullptr;
	serialization_test::roundTrip<TypeParam>(originalMoisture, restoredMoisture);
	const std::unique_ptr<CellMoistureInterface> restoredOwner(restoredMoisture);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<CellMoisture*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	std::vector<std::pair<size_t, MoistureSource*>> appliedMoisture{{19U, &source}};
	restored->deserializeCellMoisture(appliedMoisture, nullptr);

	EXPECT_EQ(restored->getPatchPriority(), 19U);
	EXPECT_EQ(restored->getMoistureSource(), &source);
	EXPECT_DOUBLE_EQ(
		restored->getTotalMaximumResourceCapacity().getValue().getValue(),
		original.getTotalMaximumResourceCapacity().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getTemperature().getTemperatureCelsius().getValue(),
		original.getTemperature().getTemperatureCelsius().getValue());
	EXPECT_DOUBLE_EQ(restored->getMoisture().getValue(), original.getMoisture().getValue());
	EXPECT_TRUE(restored->isInEnemyFreeSpace());
	EXPECT_FALSE(restored->isInCompetitorFreeSpace());
	std::unordered_set<Temperature> globalTemperatureRange;
	std::vector<Temperature> temperatureCycle;
	restored->addTemperatureRange(globalTemperatureRange, temperatureCycle);
	ASSERT_EQ(temperatureCycle.size(), 3U);
	EXPECT_EQ(globalTemperatureRange.size(), 3U);
	EXPECT_DOUBLE_EQ(temperatureCycle[0].getTemperatureCelsius().getValue(), 10.0);
	EXPECT_DOUBLE_EQ(temperatureCycle[1].getTemperatureCelsius().getValue(), 15.0);
	EXPECT_DOUBLE_EQ(temperatureCycle[2].getTemperatureCelsius().getValue(), 20.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellResourceGrowthMassAndCapacityState)
{
	const nlohmann::json growthConfig{
		{"conversionToWetMass", 2.5},
		{"cellMass", 3.75},
		{"minRH", 0.125},
		{"maxRH", 0.875}};
	ResourceSpeciesGrowth speciesGrowth(growthConfig);
	CellResourceGrowth original(nullptr, &speciesGrowth, nullptr);
	original.EdibleGrowth::setCurrentTotalWetMass(WetMass(PreciseDouble(7.5)));
	CellResourceGrowth restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_TRUE(restored.isFullCapacity(false));
	EXPECT_DOUBLE_EQ(restored.getCurrentTotalWetMass().getValue().getValue(), 7.5);
	EXPECT_DOUBLE_EQ(restored.getCurrentTotalDryMass().getValue().getValue(), 3.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellResourceGrowthPolymorphically)
{
	const nlohmann::json growthConfig{
		{"conversionToWetMass", 2.5},
		{"cellMass", 3.75},
		{"minRH", 0.125},
		{"maxRH", 0.875}};
	ResourceSpeciesGrowth speciesGrowth(growthConfig);
	CellResourceGrowth original(nullptr, &speciesGrowth, nullptr);
	original.EdibleGrowth::setCurrentTotalWetMass(WetMass(PreciseDouble(7.5)));

	CellResourceInterfaceGrowth* originalGrowth = &original;
	CellResourceInterfaceGrowth* restoredGrowth = nullptr;
	serialization_test::roundTrip<TypeParam>(originalGrowth, restoredGrowth);
	const std::unique_ptr<CellResourceInterfaceGrowth> restoredOwner(restoredGrowth);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored = dynamic_cast<const CellResourceGrowth*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_TRUE(restored->isFullCapacity(false));
	EXPECT_DOUBLE_EQ(restored->getCurrentTotalWetMass().getValue().getValue(), 7.5);
	EXPECT_DOUBLE_EQ(restored->getCurrentTotalDryMass().getValue().getValue(), 3.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesBranchCellResourceGrowthPolymorphically)
{
	const nlohmann::json growthConfig{
		{"conversionToWetMass", 2.5},
		{"cellMass", 3.75},
		{"minRH", 0.125},
		{"maxRH", 0.875}};
	ResourceSpeciesGrowth speciesGrowth(growthConfig);
	BranchCellResourceGrowth original(nullptr, &speciesGrowth);
	original.EdibleGrowth::setCurrentTotalWetMass(WetMass(PreciseDouble(11.25)));

	CellResourceInterfaceGrowth* originalGrowth = &original;
	CellResourceInterfaceGrowth* restoredGrowth = nullptr;
	serialization_test::roundTrip<TypeParam>(originalGrowth, restoredGrowth);
	const std::unique_ptr<CellResourceInterfaceGrowth> restoredOwner(restoredGrowth);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored =
		dynamic_cast<const BranchCellResourceGrowth*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_DOUBLE_EQ(restored->getMinimumEdibleBiomass().getValue().getValue(), 0.0);
	EXPECT_DOUBLE_EQ(restored->getCurrentTotalWetMass().getValue().getValue(), 11.25);
	EXPECT_DOUBLE_EQ(restored->getCurrentTotalDryMass().getValue().getValue(), 4.5);
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesGeneticsConfiguration)
{
	const AnimalSpeciesGenetics original(makeSmallAnimalSpeciesGeneticsConfig());
	AnimalSpeciesGenetics restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getNumberOfLociPerTrait(), 7U);
	EXPECT_EQ(restored.getNumberOfAllelesPerLocus(), 5U);
	EXPECT_EQ(restored.getTraitsPerModule(), 3U);
	EXPECT_EQ(restored.getNumberOfChiasmasPerChromosome(), 2U);
	ASSERT_NE(restored.getBaseTraits(BaseTraitType::growth), nullptr);
	const auto* growthValue = dynamic_cast<const SpeciesLevelTrait*>(
		restored.getBaseTraits(BaseTraitType::growth)->getValue());
	ASSERT_NE(growthValue, nullptr);
	EXPECT_DOUBLE_EQ(growthValue->getValue().getValue(), 1.25);
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesCheckpointState)
{
	const nlohmann::json config = makeSmallAnimalSpeciesConfig();
	AnimalSpecies original(
		AnimalSpecies::ID(42U),
		AnimalSpeciesID(2U),
		config,
		PreciseDouble(1.0),
		PreciseDouble(0.01),
		0U);
	original.increasePopulation(17U);

	AnimalSpecies restored;
	serialization_test::roundTrip<TypeParam>(original, restored);

	EXPECT_EQ(restored.getId(), original.getId());
	EXPECT_EQ(restored.getScientificName(), "SerializationTestAnimal");
	EXPECT_EQ(restored.getAnimalSpeciesId().getValue(), 2U);
	EXPECT_EQ(restored.getPopulation(), 17U);
	EXPECT_TRUE(restored.getForcePresenceAllResourcesInvolved());
	EXPECT_TRUE(restored.getPreserveLeftovers());
	EXPECT_TRUE(restored.getActivatedHandling());
	EXPECT_EQ(restored.getDefaultHuntingMode(), HuntingMode::grazer);
	EXPECT_EQ(restored.getSexualType(), SexualType::diploid);
	EXPECT_FLOAT_EQ(restored.getSexRatio(), 0.5F);
	EXPECT_EQ(restored.getFemaleMaxReproductionEvents(), 2U);
	EXPECT_EQ(restored.getMaleMaxReproductionEvents(), 3U);
	EXPECT_EQ(restored.getIndividualsPerInstar()[Instar(1)], 4U);
	EXPECT_EQ(restored.getIndividualsPerInstar()[Instar(3)], 1U);
	EXPECT_EQ(restored.getStatisticsIndividualsPerInstar(), 10U);
	EXPECT_DOUBLE_EQ(restored.getProbabilityDeathFromBackground(Instar(2)).getValue(), 0.02);
	EXPECT_DOUBLE_EQ(restored.getMaleMobility().getValue(), 0.8);
	EXPECT_FLOAT_EQ(restored.getActivityUnderPredationRisk(), 0.6F);
	EXPECT_DOUBLE_EQ(restored.getHabitatShiftBeforeBreedingFactor().getValue(), 1.5);
	EXPECT_DOUBLE_EQ(restored.getHabitatShiftAfterBreedingFactor().getValue(), 2.5);
	EXPECT_EQ(restored.getTimeStepsWithoutFoodForMetabolicDownregulation().getValue(), 2U);
	EXPECT_FLOAT_EQ(restored.getPercentageMetabolicDownregulation(), 0.4F);
	EXPECT_FLOAT_EQ(restored.getPercentageCostForMetabolicDownregulationVoracity(), 0.2F);
	EXPECT_FLOAT_EQ(restored.getPercentageCostForMetabolicDownregulationSearchArea(), 0.3F);
	EXPECT_FLOAT_EQ(restored.getPercentageCostForMetabolicDownregulationSpeed(), 0.4F);
	EXPECT_DOUBLE_EQ(restored.getPlasticityDueToConditionSearch().getValue(), 0.25);
	EXPECT_DOUBLE_EQ(restored.getPlasticityDueToConditionSpeed().getValue(), 0.35);
	EXPECT_DOUBLE_EQ(restored.getYodzisA().getValue(), 0.1);
	EXPECT_DOUBLE_EQ(restored.getYodzisB().getValue(), 0.75);
	EXPECT_DOUBLE_EQ(restored.getMinRelativeHumidityThreshold(Instar(3)).getValue(), 0.3);
	EXPECT_DOUBLE_EQ(restored.getPoreUsePerInstar(Instar(2)).getValue(), 0.2);
	EXPECT_DOUBLE_EQ(restored.getTotFec().getValue(), 14.0);

	const auto* restoredGrowth =
		dynamic_cast<const AnimalSpeciesGrowth*>(&restored.getGrowthBuildingBlock());
	ASSERT_NE(restoredGrowth, nullptr);
	EXPECT_EQ(restoredGrowth->getNumberOfInstars(), 3U);
	EXPECT_DOUBLE_EQ(restoredGrowth->getEggsPerBatch().getValue(), 7.0);
	ASSERT_NE(restored.getDecisionsBuildingBlock(), nullptr);
	EXPECT_DOUBLE_EQ(restored.getDecisionsBuildingBlock()->getKillProbability().getValue(), 0.65);

}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesPolymorphically)
{
	AnimalSpecies original(
		AnimalSpecies::ID(42U),
		AnimalSpeciesID(2U),
		makeSmallAnimalSpeciesConfig(),
		PreciseDouble(1.0),
		PreciseDouble(0.01),
		0U);
	original.increasePopulation(17U);

	Species* originalSpecies = &original;
	Species* restoredSpecies = nullptr;
	serialization_test::roundTrip<TypeParam>(originalSpecies, restoredSpecies);
	const std::unique_ptr<Species> restoredSpeciesOwner(restoredSpecies);
	ASSERT_NE(restoredSpeciesOwner, nullptr);
	const auto* restoredAnimalSpecies =
		dynamic_cast<const AnimalSpecies*>(restoredSpeciesOwner.get());
	ASSERT_NE(restoredAnimalSpecies, nullptr);
	EXPECT_EQ(restoredAnimalSpecies->getId(), original.getId());
	EXPECT_EQ(restoredAnimalSpecies->getAnimalSpeciesId().getValue(), 2U);
	EXPECT_EQ(restoredAnimalSpecies->getPopulation(), 17U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalSpeciesDecisionsState)
{
	const AnimalSpeciesGenetics genetics(makeSmallAnimalSpeciesGeneticsConfig());
	const nlohmann::json config{
		{"sensoryModel", {{"beta", 2.5}}},
		{"predationProbability", {
			{"additiveMechanism", true},
			{"isRemainingWeightNull", false},
			{"useGlobalMaximumPreyVoracity", true},
			{"escapeProbability", {
				{"additiveMechanism", true},
				{"isRemainingWeightNull", false},
				{"cVelocity", 0.25}}}}},
		{"edibilityValue", {
			{"additiveMechanism", true},
			{"isRemainingWeightNull", false},
			{"qualityResourceAssessment", true}}},
		{"decisionWithinPatch", {{"killProbability", 0.65}}},
		{"decisionAmongPatches", {{"weightIndividualToGlobalAssessment", 0.35}}}};
	AnimalSpeciesDecisions original(config, genetics, 2U, PreciseDouble(0.01));
	CustomIndexedVector<Instar, PreciseDouble> maximumVoracity(2U, PreciseDouble(0.0));
	maximumVoracity[Instar(1)] = PreciseDouble(13.5);
	maximumVoracity[Instar(2)] = PreciseDouble(18.75);
	original.updateMaximumVoracity(maximumVoracity);
	CustomIndexedVector<Instar, PreciseDouble> maximumPatchEdibility(2U, PreciseDouble(0.0));
	maximumPatchEdibility[Instar(1)] = PreciseDouble(2.25);
	maximumPatchEdibility[Instar(2)] = PreciseDouble(4.5);
	original.updateMaximumPatchEdibilityValueGlobal(maximumPatchEdibility);
	CustomIndexedVector<Instar, PreciseDouble> maximumPatchPredationRisk(2U, PreciseDouble(0.0));
	maximumPatchPredationRisk[Instar(1)] = PreciseDouble(0.125);
	maximumPatchPredationRisk[Instar(2)] = PreciseDouble(0.75);
	original.updateMaximumPatchPredationRiskGlobal(maximumPatchPredationRisk);
	CustomIndexedVector<Instar, PreciseDouble> maximumPatchConspecificBiomass(2U, PreciseDouble(0.0));
	maximumPatchConspecificBiomass[Instar(1)] = PreciseDouble(8.5);
	maximumPatchConspecificBiomass[Instar(2)] = PreciseDouble(15.75);
	original.updateMaximumPatchConspecificBiomassGlobal(maximumPatchConspecificBiomass);
	original.updateMaximumPredatorInteractionArea(Instar(2), PreciseDouble(6.5));
	original.updateMaximumPreyVoracity(Instar(1), PreciseDouble(9.25));

	AnimalSpeciesDecisions restored;
	serialization_test::roundTrip<TypeParam>(original, restored);
	restored.deserializeProbabilityFunctions();

	EXPECT_DOUBLE_EQ(restored.getKillProbability().getValue(), 0.65);
	EXPECT_DOUBLE_EQ(restored.getWeightIndividualToGlobalAssessment().getValue(), 0.35);
	EXPECT_TRUE(restored.getQualityResourceAssessment());
	EXPECT_DOUBLE_EQ(restored.getMaximumVoracity(Instar(1)).getValue(), 13.5);
	EXPECT_DOUBLE_EQ(restored.getMaximumVoracity(Instar(2)).getValue(), 18.75);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchEdibilityValueGlobal(Instar(1)).getValue(), 2.25);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchEdibilityValueGlobal(Instar(2)).getValue(), 4.5);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchPredationRiskGlobal(Instar(1)).getValue(), 0.125);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchPredationRiskGlobal(Instar(2)).getValue(), 0.75);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchConspecificBiomassGlobal(Instar(1)).getValue(), 8.5);
	EXPECT_DOUBLE_EQ(restored.getMaximumPatchConspecificBiomassGlobal(Instar(2)).getValue(), 15.75);
	EXPECT_DOUBLE_EQ(restored.getMaximumPredatorInteractionArea(Instar(2)).getValue(), 6.5);
	EXPECT_DOUBLE_EQ(restored.getMaximumPreyVoracity(Instar(1)).getValue(), 9.25);
	EXPECT_DOUBLE_EQ(
		restored.getSensoryModel().calculateProbability(
			PreciseDouble(4.0), PreciseDouble(10.0)).getValue(),
		original.getSensoryModel().calculateProbability(
			PreciseDouble(4.0), PreciseDouble(10.0)).getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesAnimalNonStatisticalGrowthState)
{
	const AnimalSpeciesGenetics genetics(makeSmallAnimalSpeciesGeneticsConfig());
	const Genome genome;
	const Temperature labTemperature(PreciseDouble(20.0));
	std::vector<IndividualTrait> baseIndividualTraits;
	for (Trait* trait : genetics.getBaseTraits()) {
		baseIndividualTraits.emplace_back(
			trait,
			genome,
			1U,
			1U,
			std::vector<PreciseDouble>{},
			std::vector<size_t>{},
			labTemperature,
			PreciseDouble(1.0),
			PreciseDouble(1.0),
			labTemperature);
	}
	const nlohmann::json speciesGrowthConfig{
		{"femaleWetMass", 10.0},
		{"eggDryMass", {
			{"eggDryMassFromEquation", false},
			{"equationParameters", {{"coefficient", 0.0}, {"scale", 0.0}}},
			{"value", 0.1}}},
		{"growthModel", {
			{"defaultAtTempFromLab", {{"model", "Linear"}, {"A", 0.0}}},
			{"temperature", {
				{"dependent", false},
				{"growthModelThermalChanges", nlohmann::json::array()}}}}},
		{"instarFirstReproduction", 2},
		{"ageVector", {1.5, 2.5, 3.5}},
		{"maxPlasticityKVonBertalanffy", 0.3},
		{"minPlasticityKVonBertalanffy", 0.1},
		{"coefficientForMassAforMature", 0.02},
		{"scaleForMassBforMature", 2.5},
		{"coefficientForMassA", 0.01},
		{"scaleForMassB", 2.0},
		{"betaScaleTank", 1.2},
		{"excessInvestInSize", 0.4},
		{"eggsPerBatch", {
			{"eggsPerBatchFromEquation", false},
			{"equationParameters", {
				{"interceptForEggBatchFromEquation", 0.0},
				{"slopeForEggBatchFromEquation", 0.0}}},
			{"value", 7.0}}},
		{"capitalBreeding", {
			{"enabled", false},
			{"capitalBreedingParams", {
				{"timeOfReproEventDuringCapitalBreeding", 0.0},
				{"numberOfCapitalBreeds", 0}}}}},
		{"assignedForMolt", 0.25},
		{"habitatShift", {3}},
		{"habitatShiftFactor", 12.0},
		{"moltingAgeThreshold", 1.25}};
	AnimalSpeciesGrowth speciesGrowth(
		speciesGrowthConfig,
		3U,
		std::vector<double>{2.0, 2.5, 3.0},
		labTemperature,
		PreciseDouble(0.25));
	AnimalNonStatisticalGrowth original(
		&speciesGrowth,
		Instar(1),
		false,
		TimeStep(4U),
		Gender::FEMALE,
		baseIndividualTraits,
		PreciseDouble(1.0),
		1U,
		labTemperature,
		labTemperature,
		PreciseDouble(1.0));
	original.setCurrentAge(TimeStep(17U));
	original.setMassForNextReproduction(DryMass(PreciseDouble(6.25)));
	original.setInHabitatShift(true);
	original.setMatureValue(true, Gender::FEMALE);
	original.setDryMass(
		DryMass(PreciseDouble(8.0)),
		DryMass(PreciseDouble(2.0)),
		PreciseDouble(0.4),
		false,
		Gender::FEMALE,
		false,
		TimeStep(17U));
	for (unsigned int step = 0; step < 2U; ++step) {
		const auto diapauseStatus = original.isReadyToResumeFromDiapauseOrIncreaseDiapauseTimeSteps(
			PreciseDouble(0.0), PreciseDouble(0.1));
		EXPECT_FALSE(diapauseStatus.first);
		EXPECT_FALSE(diapauseStatus.second);
	}

	AnimalGrowth* originalGrowth = &original;
	AnimalGrowth* restoredGrowth = nullptr;
	serialization_test::roundTrip<TypeParam>(originalGrowth, restoredGrowth);
	const std::unique_ptr<AnimalGrowth> restoredOwner(restoredGrowth);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<AnimalNonStatisticalGrowth*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
#ifdef DEBUG
	restored->deserializeDebugVariables();
#endif

	EXPECT_EQ(restored->getCurrentAge().getValue(), 17U);
	EXPECT_DOUBLE_EQ(restored->getMassForNextReproduction().getValue().getValue(), 6.25);
	EXPECT_TRUE(restored->isInHabitatShift());
	EXPECT_TRUE(restored->isMature());
	EXPECT_EQ(restored->getDiapauseTimeSteps().getValue(), 2U);
	EXPECT_EQ(restored->getLongevity().getValue(), original.getLongevity().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getCurrentBodySize().getValue().getValue(),
		original.getCurrentBodySize().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getCurrentEnergyTank().getValue().getValue(),
		original.getCurrentEnergyTank().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getTotalReproMass().getValue().getValue(),
		original.getTotalReproMass().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getEggDryMassAtBirth().getValue().getValue(),
		original.getEggDryMassAtBirth().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getLengthAtBirth().getValue().getValue(),
		original.getLengthAtBirth().getValue().getValue());
	EXPECT_DOUBLE_EQ(
		restored->getDateEgg().getValue().getValue(),
		original.getDateEgg().getValue().getValue());
	EXPECT_FALSE(restored->hasCapitalBreeding());
	for (unsigned int instarValue = 2U; instarValue <= 3U; ++instarValue) {
		const Instar instar(instarValue);
		EXPECT_EQ(
			restored->getInstarAge(instar).getValue(),
			original.getInstarAge(instar).getValue());
		EXPECT_DOUBLE_EQ(
			restored->getInstarLength(instar).getValue().getValue(),
			original.getInstarLength(instar).getValue().getValue());
		EXPECT_DOUBLE_EQ(
			restored->getInstarMass(instar).getValue().getValue(),
			original.getInstarMass(instar).getValue().getValue());
	}
	ASSERT_NE(restored->getIndividualGrowthModel(), nullptr);
	EXPECT_EQ(
		restored->getIndividualGrowthModel()->getType(),
		original.getIndividualGrowthModel()->getType());
	const Day growthModelAge(PreciseDouble(2.5));
	const PreciseDouble growthCoefficient(0.5);
	EXPECT_DOUBLE_EQ(
		restored->getIndividualGrowthModel()
			->calculateLength(growthModelAge, growthCoefficient)
			.getValue().getValue(),
		original.getIndividualGrowthModel()
			->calculateLength(growthModelAge, growthCoefficient)
			.getValue().getValue());
}

TYPED_TEST(SerializationRoundTripTests, PreservesSpatialTreeAnimalCheckpointState)
{
	auto speciesConfig = makeSmallAnimalSpeciesConfig();
	speciesConfig["femaleMaxReproductionEvents"] = 1U;
	AnimalSpecies species(
		AnimalSpecies::ID(42U),
		AnimalSpeciesID(2U),
		speciesConfig,
		PreciseDouble(1.0),
		PreciseDouble(0.01),
		0U);
	std::vector<Species*> existingSpecies;
	rapidcsv::Document emptyPreferences;
	rapidcsv::Document emptyProfitability;
	{
		const ScopedLogHandlerOverride discardLogs;
		species.setOntogeneticLinks(existingSpecies, emptyPreferences, emptyProfitability);
	}
	MoistureSource moistureSource(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	LeafTerrainCell terrainCell(
		std::vector<PreciseDouble>{PreciseDouble(4.0)},
		nullptr,
		new PointSpatialTree({1U, 2U}, 0U),
		&moistureSource);
	SpatialTreeAnimal original(
		Instar(1U), &species, &terrainCell, TimeStep(4U), PreciseDouble(1.0));
	original.getMutableGrowthBuildingBlock().setCurrentAge(TimeStep(17U));
	original.setAgeOfLastMoultOrReproduction(TimeStep(9U));
	original.setDateOfDeath(Day(PreciseDouble(12.5)));
	original.setInBreedingZone(true);
	original.setPredatedByID(id_type(87U));
	PointContinuous position;
	setPositionAxisValue(position, 0U, PreciseDouble(0.25));
	setPositionAxisValue(position, 1U, PreciseDouble(0.75));
	original.setPosition(position);

	Animal* originalAnimal = &original;
	Animal* restoredAnimal = nullptr;
	serialization_test::roundTrip<TypeParam>(originalAnimal, restoredAnimal);
	const std::unique_ptr<Animal> restoredOwner(restoredAnimal);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<SpatialTreeAnimal*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	// Species and terrain-cell pointers are runtime links and are rebound after loading.
	restored->setSpecies(&species);
	restored->setTerrainCell(&terrainCell);
#ifdef DEBUG
	restored->deserializeDebugVariables();
#endif

	EXPECT_EQ(restored->getId(), original.getId());
	EXPECT_EQ(restored->getSpecies(), &species);
	EXPECT_EQ(restored->getTerrainCell(), &terrainCell);
	EXPECT_EQ(restored->getAnimalSpeciesId().getValue(), 2U);
	EXPECT_EQ(restored->getLifeStage(), original.getLifeStage());
	EXPECT_EQ(restored->getGender(), original.getGender());
	EXPECT_EQ(restored->getInstarToEvaluateCells().getValue(), 0U);
	EXPECT_EQ(restored->getGrowthBuildingBlock().getCurrentAge().getValue(), 17U);
	EXPECT_EQ(restored->getAgeOfLastMoultOrReproduction().getValue(), 9U);
	EXPECT_DOUBLE_EQ(restored->getDateOfDeath().getValue().getValue(), 12.5);
	EXPECT_DOUBLE_EQ(getPositionAxisValue(restored->getPosition(), 0U).getValue(), 0.25);
	EXPECT_DOUBLE_EQ(getPositionAxisValue(restored->getPosition(), 1U).getValue(), 0.75);
	EXPECT_EQ(
		restored->getGenetics().getBaseIndividualTraits().size(),
		original.getGenetics().getBaseIndividualTraits().size());
}

TYPED_TEST(SerializationRoundTripTests, PreservesLeafTerrainCellAndApplicatorState)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<LeafTerrainCell> original(new LeafTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(4.0)},
		nullptr,
		new PointSpatialTree({1U, 2U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(17U, true);
	original->getMutablePatchApplicator().addResourceBiomass(
		WetMass(PreciseDouble(2.5)));

	LeafTerrainCell* restored = nullptr;
	LeafTerrainCell* originalPointer = original.get();
	serialization_test::roundTrip<TypeParam>(originalPointer, restored);
	const std::unique_ptr<LeafTerrainCell> restoredOwner(restored);
	ASSERT_NE(restoredOwner, nullptr);
	EXPECT_TRUE(restored->isLeaf());
	EXPECT_EQ(restored->getPosition().getDepth(), 0U);
	EXPECT_DOUBLE_EQ(restored->getSize().getValue(), 4.0);
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 17U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
	EXPECT_DOUBLE_EQ(
		restored->getPatchApplicator().getTotalResourceBiomass().getValue().getValue(),
		2.5);
}

TYPED_TEST(SerializationRoundTripTests, PreservesLeafTerrainCellPolymorphically)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<LeafTerrainCell> original(new LeafTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(4.0)},
		nullptr,
		new PointSpatialTree({1U, 2U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(17U, true);

	SpatialTreeTerrainCell* originalCell = original.get();
	SpatialTreeTerrainCell* restoredCell = nullptr;
	serialization_test::roundTrip<TypeParam>(originalCell, restoredCell);
	const std::unique_ptr<SpatialTreeTerrainCell> restoredOwner(restoredCell);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored = dynamic_cast<const LeafTerrainCell*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_TRUE(restored->isLeaf());
	EXPECT_EQ(restored->getPosition().getDepth(), 0U);
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 17U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
}

TYPED_TEST(SerializationRoundTripTests, RestoresLeafCellResourceOwnerAndSpeciesLinks)
{
	SerializationMapWorld world;
	MoistureSource moistureSource(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	MoistureSource unrelatedMoistureSource(
		makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	const nlohmann::json speciesConfig{
		{"name", "test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies species(
		ResourceSpecies::ID(3U), ResourceSpecies::ResourceID(9U), speciesConfig);
	ResourceSource unrelatedResourceSource(&species);
	const nlohmann::json resourceSourceConfig{
		{"resourceMaximumCapacityDensity", 5.0},
		{"edibleFractionOfMaxCarryingCapacity", 1.0},
		{"patchSpread", false},
		{"growthDynamics", {
			{"dynamicsType", "GrowthRate"},
			{"growthRateParams", {
				{"initialValue", 0.2},
				{"variableIntrinsicRateOfIncrease", false},
				{"rMaxScale", 0.5}}}}}};
	ResourceSource resourceSource(
		resourceSourceConfig,
		&species,
		PreciseDouble(100.0),
		PreciseDouble(1.0),
		PreciseDouble(1.0));
	std::unique_ptr<LeafTerrainCell> original(new LeafTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(4.0)},
		nullptr,
		new PointSpatialTree({1U, 2U}, 0U),
		&moistureSource));
	std::vector<std::vector<std::vector<CellResource*>>> landscapeResources(
		2U, std::vector<std::vector<CellResource*>>(3U));
	original->getMutablePatchApplicator().addResourceSpecies(
		&world, landscapeResources, species, &resourceSource);
	auto& originalResource = original->getMutablePatchApplicator().getMutableCellResource(0U);
	originalResource.applySource(&world, &resourceSource, 23U);
	originalResource.getMutableGrowthBuildingBlock().addBiomass(
		WetMass(PreciseDouble(1.0)), false);
	const double originalCellBiomass = original->getPatchApplicator()
		.getTotalResourceBiomass().getValue().getValue();

	LeafTerrainCell* restored = nullptr;
	LeafTerrainCell* originalPointer = original.get();
	serialization_test::roundTrip<TypeParam>(originalPointer, restored);
	const std::unique_ptr<LeafTerrainCell> restoredOwner(restored);
	ASSERT_NE(restoredOwner, nullptr);
	std::vector<ResourceSpecies*> existingResourceSpecies{&species};
	restored->getMutablePatchApplicator().deserializeSpecies(existingResourceSpecies);
	std::vector<std::pair<size_t, MoistureSource*>> appliedMoisture{
		{1U, &unrelatedMoistureSource}, {0U, &moistureSource}};
	std::vector<std::vector<std::pair<size_t, ResourceSource*>>> appliedResources{
		{{22U, &unrelatedResourceSource}, {23U, &resourceSource}}};
	restored->getMutablePatchApplicator().deserializeSources(appliedMoisture, appliedResources);

	auto& restoredResource = restored->getMutablePatchApplicator().getMutableCellResource(0U);
	EXPECT_EQ(restored->getPatchApplicator().getCellMoisture().getMoistureSource(),
		&moistureSource);
	EXPECT_EQ(restoredResource.getSpecies(), &species);
	EXPECT_EQ(&restoredResource.getGrowthBuildingBlock().getSource(), &resourceSource);
	EXPECT_DOUBLE_EQ(
		restored->getPatchApplicator().getTotalResourceBiomass().getValue().getValue(),
		originalCellBiomass);
	const WetMass addedBiomass(PreciseDouble(0.25));
	restoredResource.getMutableGrowthBuildingBlock().addBiomass(addedBiomass, false);
	EXPECT_DOUBLE_EQ(
		restored->getPatchApplicator().getTotalResourceBiomass().getValue().getValue(),
		originalCellBiomass + addedBiomass.getValue().getValue());
	const DryMass availableDryMass = restoredResource.calculateDryMassAvailable(
		true, nullptr, PreciseDouble(0.0));
	EXPECT_DOUBLE_EQ(
		availableDryMass.getValue().getValue(),
		restoredResource.getGrowthBuildingBlock().getCurrentTotalWetMass()
			.getValue().getValue() / 2.5);
}

TYPED_TEST(SerializationRoundTripTests, PreservesBranchTerrainCellAndApplicatorState)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<BranchTerrainCell> original(new BranchTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(8.0), PreciseDouble(4.0)},
		2U,
		new PointSpatialTree({0U, 0U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(31U, true);
	original->getMutablePatchApplicator().addResourceBiomass(
		WetMass(PreciseDouble(8.75)));
	original->getMutablePatchApplicator().setTotalFullCapacity(true);
	ASSERT_FALSE(original->getChildrenTerrainCells().empty());
	original->getMutableChildTerrainCell(0)->getMutablePatchApplicator()
		.getMutableCellObstacle().applySource(37U, true);

	BranchTerrainCell* restored = nullptr;
	BranchTerrainCell* originalPointer = original.get();
	serialization_test::roundTrip<TypeParam>(originalPointer, restored);
	const std::unique_ptr<BranchTerrainCell> restoredOwner(restored);
	ASSERT_NE(restoredOwner, nullptr);
	EXPECT_DOUBLE_EQ(restored->getSize().getValue(), 8.0);
	EXPECT_EQ(restored->getChildrenTerrainCells().size(),
		original->getChildrenTerrainCells().size());
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 31U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
	EXPECT_TRUE(restored->getPatchApplicator().isTotalFullCapacity());
	EXPECT_DOUBLE_EQ(
		restored->getPatchApplicator().getTotalResourceBiomass().getValue().getValue(),
		8.75);
	EXPECT_EQ(
		restored->getChildTerrainCell(0)->getPatchApplicator()
			.getCellObstacle().getPatchPriority(),
		37U);
	const BranchTerrainCell* const restoredParent = restored;
	EXPECT_EQ(restored->getChildTerrainCell(0)->getParent(), restoredParent);
}

TYPED_TEST(SerializationRoundTripTests, PreservesBranchTerrainCellPolymorphically)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<BranchTerrainCell> original(new BranchTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(8.0), PreciseDouble(4.0)},
		2U,
		new PointSpatialTree({0U, 0U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(31U, true);

	SpatialTreeTerrainCell* originalCell = original.get();
	SpatialTreeTerrainCell* restoredCell = nullptr;
	serialization_test::roundTrip<TypeParam>(originalCell, restoredCell);
	const std::unique_ptr<SpatialTreeTerrainCell> restoredOwner(restoredCell);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored = dynamic_cast<const BranchTerrainCell*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_FALSE(restored->isLeaf());
	EXPECT_EQ(restored->getChildrenTerrainCells().size(),
		original->getChildrenTerrainCells().size());
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 31U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
}

TYPED_TEST(SerializationRoundTripTests, PreservesRootTerrainCellTreeState)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<RootTerrainCell> original(new RootTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(8.0), PreciseDouble(4.0)},
		2U,
		new PointSpatialTree({0U, 0U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(43U, true);
	original->getMutableChildTerrainCell(0)->getMutablePatchApplicator()
		.getMutableCellObstacle().applySource(47U, true);

	RootTerrainCell* restored = nullptr;
	RootTerrainCell* originalPointer = original.get();
	serialization_test::roundTrip<TypeParam>(originalPointer, restored);
	const std::unique_ptr<RootTerrainCell> restoredOwner(restored);
	ASSERT_NE(restoredOwner, nullptr);
	EXPECT_EQ(restored->getParent(), nullptr);
	EXPECT_EQ(restored->getChildrenTerrainCells().size(),
		original->getChildrenTerrainCells().size());
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 43U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
	EXPECT_EQ(
		restored->getChildTerrainCell(0)->getPatchApplicator()
			.getCellObstacle().getPatchPriority(),
		47U);
}

TYPED_TEST(SerializationRoundTripTests, PreservesRootTerrainCellPolymorphically)
{
	MoistureSource source(makeSmallMoistureSourceConfig(), PreciseDouble(1.0));
	std::unique_ptr<RootTerrainCell> original(new RootTerrainCell(
		std::vector<PreciseDouble>{PreciseDouble(8.0), PreciseDouble(4.0)},
		2U,
		new PointSpatialTree({0U, 0U}, 0U),
		&source));
	original->getMutablePatchApplicator().getMutableCellObstacle().applySource(43U, true);

	SpatialTreeTerrainCell* originalCell = original.get();
	SpatialTreeTerrainCell* restoredCell = nullptr;
	serialization_test::roundTrip<TypeParam>(originalCell, restoredCell);
	const std::unique_ptr<SpatialTreeTerrainCell> restoredOwner(restoredCell);
	ASSERT_NE(restoredOwner, nullptr);
	const auto* restored = dynamic_cast<const RootTerrainCell*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);

	EXPECT_EQ(restored->getParent(), nullptr);
	EXPECT_EQ(restored->getChildrenTerrainCells().size(),
		original->getChildrenTerrainCells().size());
	EXPECT_EQ(restored->getPatchApplicator().getCellObstacle().getPatchPriority(), 43U);
	EXPECT_TRUE(restored->getPatchApplicator().getCellObstacle().isObstacle());
}

TYPED_TEST(SerializationRoundTripTests, PreservesCellResourceState)
{
	SerializationMapWorld world;
	const nlohmann::json speciesConfig{
		{"name", "test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies species(
		ResourceSpecies::ID(3U), ResourceSpecies::ResourceID(9U), speciesConfig);
	ResourceSource source(&species);
	CellResource original(&world, nullptr, 23U, species, &source);
	original.getMutableGrowthBuildingBlock().EdibleGrowth::setCurrentTotalWetMass(
		WetMass(PreciseDouble(7.5)));

	CellResourceInterface* originalResource = &original;
	CellResourceInterface* restoredResource = nullptr;
	serialization_test::roundTrip<TypeParam>(originalResource, restoredResource);
	const std::unique_ptr<CellResourceInterface> restoredOwner(restoredResource);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<CellResource*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	restored->setSpecies(&species);
	std::vector<std::pair<size_t, ResourceSource*>> appliedResources{{23U, &source}};
	restored->deserializeCellResource(appliedResources);

	EXPECT_EQ(restored->getPatchPriority(), 23U);
	EXPECT_EQ(restored->getId(), original.getId());
	EXPECT_EQ(restored->getSpecies(), &species);
	EXPECT_EQ(restored->getResourceSpeciesIndex(), 9U);
	EXPECT_EQ(&restored->getGrowthBuildingBlock().getSource(), &source);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getCurrentTotalWetMass().getValue().getValue(),
		7.5);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getCurrentTotalDryMass().getValue().getValue(),
		3.0);
}

TYPED_TEST(SerializationRoundTripTests, PreservesBranchCellResourcePolymorphically)
{
	const nlohmann::json speciesConfig{
		{"name", "test resource"},
		{"growthModule", {
			{"conversionToWetMass", 2.5},
			{"cellMass", 3.75},
			{"minRH", 0.125},
			{"maxRH", 0.875}}}};
	ResourceSpecies species(
		ResourceSpecies::ID(3U), ResourceSpecies::ResourceID(9U), speciesConfig);
	BranchCellResource original(nullptr, 29U, species);
	original.getMutableGrowthBuildingBlock().EdibleGrowth::setCurrentTotalWetMass(
		WetMass(PreciseDouble(7.5)));

	CellResourceInterface* originalResource = &original;
	CellResourceInterface* restoredResource = nullptr;
	serialization_test::roundTrip<TypeParam>(originalResource, restoredResource);
	const std::unique_ptr<CellResourceInterface> restoredOwner(restoredResource);
	ASSERT_NE(restoredOwner, nullptr);
	auto* restored = dynamic_cast<BranchCellResource*>(restoredOwner.get());
	ASSERT_NE(restored, nullptr);
	restored->setSpecies(&species);

	EXPECT_EQ(restored->getPatchPriority(), 29U);
	EXPECT_EQ(restored->getResourceSpeciesIndex(), 9U);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getCurrentTotalWetMass().getValue().getValue(),
		7.5);
	EXPECT_DOUBLE_EQ(
		restored->getGrowthBuildingBlock().getCurrentTotalDryMass().getValue().getValue(),
		3.0);
}

}
