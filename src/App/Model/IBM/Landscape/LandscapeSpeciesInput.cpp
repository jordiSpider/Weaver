#include "App/Model/IBM/Landscape/Landscape.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <fmt/format.h>
#include <rapidcsv.h>

#include "Misc/LogManager.h"
#include "LandscapeConfigFiles.h"

using namespace std;
using json = nlohmann::json;
namespace fs = std::filesystem;

bool Landscape::readAnimalSpeciesFromJSONFiles(const fs::path& configPath, CustomIndexedVector<AnimalSpeciesID, CustomIndexedVector<Instar, unsigned int>>& initialPopulation)
{
	LogManager::emit("Reading all animal species from JSON files ... \n");

	fs::path animalsFolder = configPath / ANIMALS_FOLDER_NAME;
	bool newAnimalSpecies = false;
	vector<json> animalConfigs;

	landscape_detail::forEachJsonConfig(animalsFolder, false, [&](const fs::path&, json& animalConfig) {
		animalConfigs.push_back(std::move(animalConfig));
	});

	std::sort(animalConfigs.begin(), animalConfigs.end(), [](const json& left, const json& right) {
		return left.at("animal").at("name").get<string>() < right.at("animal").at("name").get<string>();
	});

	for(json& animalConfig : animalConfigs)
	{
		LogManager::emit(fmt::format(" - Animal scientific name: {}\n", animalConfig["animal"]["name"].get<string>()));
		addAnimalSpecies(animalConfig, initialPopulation);
		newAnimalSpecies = true;
	}

	LogManager::emit("DONE\n\n");
	return newAnimalSpecies;
}

void Landscape::readAnimalPopulationAdditionsFromJSONFiles(const fs::path& configPath, CustomIndexedVector<AnimalSpeciesID, CustomIndexedVector<Instar, unsigned int>>& initialPopulation)
{
	const fs::path additionsFolder = configPath / "population_changes" / "additions";

	landscape_detail::forEachJsonConfig(additionsFolder, false, [&](const fs::path& path, json& addition) {
		const string speciesName = addition.at("species").get<string>();
		const vector<unsigned int> individualsPerInstar = addition.at("individualsPerInstar").get<vector<unsigned int>>();
		AnimalSpecies* animalSpecies = nullptr;
		for (AnimalSpecies* existingSpecies : getMutableExistingAnimalSpecies())
		{
			if (existingSpecies->getScientificName() == speciesName)
			{
				animalSpecies = existingSpecies;
				break;
			}
		}

		if (animalSpecies == nullptr)
		{
			throwLineInfoException(fmt::format("Population addition '{}' refers to animal species '{}' that does not exist in the checkpoint.", path.string(), speciesName));
		}

		const size_t numberOfInstars = animalSpecies->getGrowthBuildingBlock().getNumberOfInstars();

		if (individualsPerInstar.size() != numberOfInstars)
		{
			throwLineInfoException(fmt::format("Population addition '{}' has {} instar counts for species '{}', which has {} instars.", path.string(), individualsPerInstar.size(), speciesName, numberOfInstars));
		}

		auto& currentPopulation = initialPopulation[animalSpecies->getAnimalSpeciesId()];
		if (currentPopulation.empty())
		{
			currentPopulation.resize(numberOfInstars, 0u);
		}
		else if (currentPopulation.size() != numberOfInstars)
		{
			throwLineInfoException(fmt::format("Initial population for species '{}' has {} instar counts, expected {}.", speciesName, currentPopulation.size(), numberOfInstars));
		}

		for (size_t instar = 0; instar < numberOfInstars; ++instar)
		{
			if (individualsPerInstar[instar] > std::numeric_limits<unsigned int>::max() - currentPopulation[instar])
			{
				throwLineInfoException(fmt::format("Population addition '{}' overflows the count for species '{}' at instar {}.", path.string(), speciesName, instar));
			}
			currentPopulation[instar] += individualsPerInstar[instar];
		}

		LogManager::emit(fmt::format(" - Added population to animal species {} from '{}'.\n", speciesName, path.filename().string()));
	});
}

void Landscape::setOntogeneticLinks(const fs::path& configPath)
{
	rapidcsv::Document ontogeneticLinksPreference((configPath / "ontogeneticLinksPreference.csv").string(), rapidcsv::LabelParams(0, 0));
	rapidcsv::Document ontogeneticLinksProfitability((configPath / "ontogeneticLinksProfitability.csv").string(), rapidcsv::LabelParams(0, 0));


	for(AnimalSpecies* animalSpecies : getMutableExistingAnimalSpecies())
	{
		LogManager::emit(fmt::format("Animal species {} eats: \n", animalSpecies->getScientificName()));

		animalSpecies->setOntogeneticLinks(getExistingSpecies(), ontogeneticLinksPreference, ontogeneticLinksProfitability);
	}


	for(size_t i = 0; i < landscapeAnimals.size(); i++)
	{
		landscapeAnimals[i]->setInitialPreferences(getTimeStepsPerDay());
	}
}

bool Landscape::readResourceSpeciesFromJSONFiles(const fs::path& configPath)
{
	LogManager::emit("Reading all resource species from JSON files ... \n");

	fs::path resourceFolder = (configPath / RESOURCE_FOLDER_NAME);
	bool newResourceSpecies = false;
	vector<json> resourceConfigs;

	landscape_detail::forEachJsonConfig(resourceFolder, false, [&](const fs::path&, json& resourceConfig) {
		resourceConfigs.push_back(std::move(resourceConfig));
	});

	std::sort(resourceConfigs.begin(), resourceConfigs.end(), [](const json& left, const json& right) {
		return left.at("resource").at("name").get<string>() < right.at("resource").at("name").get<string>();
	});

	for(json& resourceConfig : resourceConfigs)
	{
		LogManager::emit(fmt::format(" - Resource scientific name: {}\n\n", resourceConfig["resource"]["name"].get<string>()));
		addResourceSpecies(resourceConfig);
		newResourceSpecies = true;
	}

	return newResourceSpecies;
}
