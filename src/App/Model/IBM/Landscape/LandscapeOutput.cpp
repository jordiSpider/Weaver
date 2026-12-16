#include "App/Model/IBM/Landscape/Landscape.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include <filesystem>
#include <iterator>
#include <string>

#include <fmt/format.h>
#include <magic_enum/magic_enum.hpp>

#include "App/IO/StorageBridge.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Genetics/Traits/DefinitionSection/IndividualLevelTrait.h"
#include "Misc/EnumClass.h"

namespace fs = std::filesystem;

void Landscape::initializeOutputFiles(fs::path configPath)
{
	fmt::format_to(fmt::appender(versionsBuffer),
		"PROGRAM_VERSION:{}\nSCHEMA_VERSION:{}\nSERIALIZATION_VERSION:{}\n",
		WEAVER_PROGRAM_VERSION, WEAVER_SCHEMA_VERSION, WEAVER_SERIALIZATION_VERSION
	);

	StorageBridge::writeFullFilePackToDisk(resultFolder / fs::path("versions.txt"), "", versionsBuffer);

	fs::create_directories(resultFolder / fs::path("config"));

	for (const auto& entry : fs::directory_iterator(configPath)) {
		fs::path destinationPath = resultFolder / fs::path("config") / entry.path().filename();

		if (fs::is_directory(entry.path())) {
			fs::copy(entry.path(), destinationPath, fs::copy_options::recursive);
		} else {
			fs::copy_file(entry.path(), destinationPath, fs::copy_options::overwrite_existing);
		}
	}

	if(getSaveAnimalConstitutiveTraits())
	{
		fs::create_directories(resultFolder / fs::path("animal_constitutive_traits"));

		animalConstitutiveTraitsFilePath.resize(getExistingAnimalSpecies().size());

		std::string animalConstitutiveTraitsHeader;

		animalConstitutiveTraitsHeader.append("id\tspecies");

		for(unsigned int axis = 0; axis < DIMENSIONS; axis++)
		{
			animalConstitutiveTraitsHeader.append(fmt::format("\t{}", magic_enum::enum_names<Axis>()[axis]));
		}

		animalConstitutiveTraitsHeader.append("\tg_numb_prt1\tg_numb_prt2\tID_prt1\tID_prt2\tdateEgg");

		for(const auto &animalSpecies : getExistingAnimalSpecies())
		{
			std::string header = animalConstitutiveTraitsHeader;

			for (Trait::ExecutionOrder order : EnumClass<Trait::ExecutionOrder>::getEnumValues())
			{
				for (Trait* trait : animalSpecies->getMutableGenetics().getAllTraits()[order])
				{
					if (trait->getValue()->getType() == IndividualLevelTrait::Type::IndividualLevel)
					{
						fmt::format_to(std::back_inserter(header), "\t{}",
							static_cast<IndividualLevelTrait*>(trait->getValue())->getTraitStr()
						);
					}
				}
			}

			std::filesystem::path filePath = resultFolder / fs::path("animal_constitutive_traits") / (animalSpecies->getScientificNameReplaced() + ".txt");

			animalConstitutiveTraitsFilePath[animalSpecies->getAnimalSpeciesId()] = filePath;

			StorageBridge::writeHeaderPackToDisk(filePath, header);
		}
	}

	if(saveGenetics)
	{
		for(const auto &animalSpecies : getExistingAnimalSpecies())
		{
			animalSpecies->initializeGeneticFiles(resultFolder / fs::path("genetics"));
		}
	}

	if(saveExtendedDailySummary)
	{
		std::string header = "day";

		for (const ResourceSpecies* resourceSpecies : getResourceSpeciesInAlphabeticalOrder())
		{
			fmt::format_to(std::back_inserter(header), "\t{}_biomass",
				resourceSpecies->getScientificNameReplaced()
			);
		}

		for (const AnimalSpecies* animalSpecies : getAnimalSpeciesInAlphabeticalOrder())
		{
			for (const LifeStage& lifeStage : EnumClass<LifeStage>::getEnumValues())
			{
				fmt::format_to(std::back_inserter(header), "\t{}_{}",
					animalSpecies->getScientificNameReplaced(),
					EnumClass<LifeStage>::to_string(lifeStage)
				);
			}
		}

		StorageBridge::writeHeaderPackToDisk(resultFolder / fs::path("extendedDailySummary.txt"), header);
	}

	if(saveMovements)
	{
		StorageBridge::writeHeaderPackToDisk(resultFolder / (std::string("movements.txt")), "timeStep\tid\tstartPointX\tstartPointY\tendPointX\tendPointY\tdistanceTravelled\tsearchAreaRadius\texhausted");
	}

	if(saveEdibilitiesFile)
	{
		StorageBridge::writeHeaderPackToDisk(resultFolder / (std::string("edibilities.txt")), "timeStep\tsearcherId\tsearcherSpecies\tfoodMass\tpredatorId\tpredatorSpecies\tpredatorDryMass\tpredatedId\tpredatedSpecies\tpredatedDryMass\tpredationProbability\tedibility\tpreference\texperience");
	}

	if(isCheckpointsEnabled())
	{
		fs::create_directories(resultFolder / fs::path("checkpoints"));
	}
}
