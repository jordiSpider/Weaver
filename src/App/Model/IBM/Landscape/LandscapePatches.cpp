#include "App/Model/IBM/Landscape/Landscape.h"

#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include "Misc/LogManager.h"
#include "App/Model/IBM/Landscape/Map/Patches/Source/HabitatDomainSource.h"
#include "App/Model/IBM/Landscape/Map/Patches/Source/ObstacleSource.h"
#include "LandscapeConfigFiles.h"

using namespace std;
using json = nlohmann::json;
namespace fs = std::filesystem;

bool Landscape::readResourcePatchesFromJSONFiles(const fs::path& configPath)
{
	bool newResourcePatches = false;

	LogManager::emit("Reading all resource patches from JSON files ... \n");

	vector<PatchPriorityQueue> resourcePatchesToAplly(getExistingResourceSpecies().size());

	fs::path resourcePatchesFolder = (configPath / "patches" / "resource");

	landscape_detail::forEachJsonConfig(resourcePatchesFolder, false, [&](const fs::path& path, json& ptMain) {
		bool foundResourceSpecies = false;
		size_t resourceSpeciesId = 0u;
		for(const ResourceSpecies* const &resourceSpecies : getExistingResourceSpecies())
		{
			if(resourceSpecies->getScientificName() == ptMain["patch"]["resourceSpecies"].get<string>())
			{
				resourceSpeciesId = resourceSpecies->getResourceSpeciesId();
				foundResourceSpecies = true;
			}
		}

		if(!foundResourceSpecies)
		{
			throwLineInfoException("The resource species associated with the patch has not been found.");
		}

		resourcePatchesToAplly[resourceSpeciesId].push(make_unique<Patch>(
			new ResourceSource(
				ptMain["patch"]["source"], getMutableExistingResourceSpecies()[resourceSpeciesId],
				getMap()->getMinHyperVolume(), getScaleMass(), getTimeStepsPerDay()
			),
			ptMain["patch"], path.string()
		));

		newResourcePatches = true;
	});


	for(const ResourceSpecies* const &resourceSpecies : getExistingResourceSpecies())
	{
		LogManager::emit(fmt::format(" - Resource scientific name: {}\n\n", resourceSpecies->getScientificName()));

		while(!resourcePatchesToAplly[resourceSpecies->getResourceSpeciesId()].empty())
		{
			const bool isApplied = applyPatch(*resourcePatchesToAplly[resourceSpecies->getResourceSpeciesId()].top());

			if(isApplied)
			{
				addAppliedResource(static_cast<ResourceSource* const>(resourcePatchesToAplly[resourceSpecies->getResourceSpeciesId()].top()->moveSource()), resourcePatchesToAplly[resourceSpecies->getResourceSpeciesId()].top()->getPriority());
			}

			resourcePatchesToAplly[resourceSpecies->getResourceSpeciesId()].pop();
		}
	}

	return newResourcePatches;
}

void Landscape::readObstaclePatchesFromJSONFiles(const fs::path& configPath)
{
	LogManager::emit("Reading obstacle patches from JSON files ... \n");

	PatchPriorityQueue obstaclePatchesToAplly;

	fs::path obstacleFolder = (configPath / OBSTACLE_FOLDER_NAME);

	landscape_detail::forEachJsonConfig(obstacleFolder, true, [&](const fs::path& path, json& ptMain) {
		obstaclePatchesToAplly.push(make_unique<Patch>(new ObstacleSource(ptMain["patch"]["porosity"]), ptMain["patch"], path.string()));
	});

	while(!obstaclePatchesToAplly.empty())
	{
		applyPatch(*obstaclePatchesToAplly.top());
		obstaclePatchesToAplly.pop();
	}
}

void Landscape::readHabitatDomainPatchesFromJSONFiles(const fs::path& configPath)
{
	LogManager::emit("Reading habitat domain patches from JSON files ... \n");

	PatchPriorityQueue habitatDomainPatchesToAplly;

	fs::path habitatDomainFolder = (configPath / HABITAT_DOMAIN_FOLDER_NAME);

	landscape_detail::forEachJsonConfig(habitatDomainFolder, true, [&](const fs::path& path, json& ptMain) {
		habitatDomainPatchesToAplly.push(make_unique<Patch>(new HabitatDomainSource(ptMain["patch"]["source"], getExistingAnimalSpecies()), ptMain["patch"], path.string()));
	});

	while(!habitatDomainPatchesToAplly.empty())
	{
		applyPatch(*habitatDomainPatchesToAplly.top());
		habitatDomainPatchesToAplly.pop();
	}
}

void Landscape::readMoisturePatchesFromJSONFiles(const fs::path& configPath)
{
	LogManager::emit("Reading moisture patches from JSON files ... \n");

	PatchPriorityQueue moisturePatchesToAplly;

	fs::path moistureFolder = (configPath / MOISTURE_FOLDER_NAME);

	landscape_detail::forEachJsonConfig(moistureFolder, true, [&](const fs::path& path, json& ptMain) {
		moisturePatchesToAplly.push(make_unique<Patch>(new MoistureSource(ptMain["patch"]["source"], getTimeStepsPerDay()), ptMain["patch"], path.string()));
	});

	while(!moisturePatchesToAplly.empty())
	{
		const bool isApplied = applyPatch(*moisturePatchesToAplly.top());

		if(isApplied)
		{
			addAppliedMoisture(static_cast<MoistureSource* const>(moisturePatchesToAplly.top()->moveSource()), moisturePatchesToAplly.top()->getPriority());
		}

		moisturePatchesToAplly.pop();
	}
}

bool Landscape::applyPatch(Patch& patch)
{
	LogManager::emit(fmt::format("{}\n\n", patch.getDescription()));

	return landscapeMap->applyPatch(this, patch, fixedSeedValue);
}

void Landscape::addAppliedMoisture(MoistureSource* const source, const size_t priority)
{
	appliedMoisture.push_back(make_pair<>(priority, source));
}

void Landscape::addAppliedResource(ResourceSource* const source, const size_t priority)
{
	appliedResource[source->getResourceSpeciesId()].push_back(make_pair<>(priority, source));
}
