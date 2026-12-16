
#include "App/Model/IBM/IBM.h"

#include <charconv>
#include <cctype>
#include <limits>
#include <locale>
#include <string>

#include "Misc/JsonValidator/ConfigurationValidator.h"
#include "Misc/JsonValidator/EmbeddedConfigurationSchemas.h"

#include "Misc/LogManager.h"



using namespace std;
using json = nlohmann::json;
namespace fs = std::filesystem;

namespace {
	class NonFiniteNumGet : public std::num_get<char> {
		using Iterator = std::num_get<char>::iter_type;

		Iterator do_get(Iterator begin, Iterator end, std::ios_base&, std::ios_base::iostate& error, double& value) const override {
			std::string token;
			auto current = begin;
			while (current != end && !std::isspace(static_cast<unsigned char>(*current))) {
				token.push_back(*current);
				++current;
			}

			const char* tokenBegin = token.data();
			const char* tokenEnd = tokenBegin + token.size();
			if (tokenBegin != tokenEnd && *tokenBegin == '+') {
				++tokenBegin;
			}
			const auto result = std::from_chars(tokenBegin, tokenEnd, value, std::chars_format::general);
			if (token.empty() || result.ec != std::errc{} || result.ptr != tokenEnd) {
				error = std::ios_base::failbit;
				if (current == end) {
					error |= std::ios_base::eofbit;
				}
				return current;
			}

			error = current == end ? std::ios_base::eofbit : std::ios_base::goodbit;
			return current;
		}
	};
}


IBM::IBM()
	: Model()
{

}

IBM::~IBM()
{

}

pair<bool,fs::path> IBM::existsCheckpoint(const fs::path& checkpointFolderPath, const bool isBinaryCheckpoint) {
    if (!fs::exists(checkpointFolderPath) || !fs::is_directory(checkpointFolderPath)) {
        return make_pair<>(false, fs::path());
    }

    for (const auto& entry : fs::directory_iterator(checkpointFolderPath)) {
        if (fs::is_regular_file(entry)) {
			if(isBinaryCheckpoint) {
				if (entry.path().extension() == ".bin") {
					return make_pair<>(true, entry.path());
				}
			}
			else {
				if (entry.path().extension() == ".txt") {
					return make_pair<>(true, entry.path());
				}
			}
        }
    }

    return make_pair<>(false, fs::path());
}

void IBM::run(const RunMode runMode, const fs::path& inputConfigPath, const fs::path& outputFolderPath)
{
	Landscape* myLandscape = nullptr;

	const bool checkpointConfiguration = runMode != RunMode::FromConfig;
	const auto configurationStructure = checkpointConfiguration ?
		WeaverEmbeddedSchemas::checkpointConfigurationStructure : WeaverEmbeddedSchemas::configurationStructure;
	ConfigurationValidator validator(configurationStructure,
		WeaverEmbeddedSchemas::configurationConstraints, WeaverEmbeddedSchemas::jsonSchemas());
	const auto validationMode = checkpointConfiguration ? ConfigurationValidationMode::FromCheckpoint : ConfigurationValidationMode::FromConfig;
	auto validation = validator.validate(inputConfigPath, WEAVER_SCHEMA_VERSION, validationMode);
	if (!validation.valid()) throwLineInfoException("Configuration validation failed:\n" + validation.toPrettyString());
	if (validation.hasWarnings()) {
		std::string warningMessage = "Configuration validation produced warnings:\n";
		for (const auto& warning : validation.warnings) {
			warningMessage += " - ";
			if (!warning.file.empty()) warningMessage += warning.file;
			if (!warning.instancePath.empty()) warningMessage += warning.instancePath;
			if (!warning.file.empty() || !warning.instancePath.empty()) warningMessage += ": ";
			warningMessage += warning.message;
			if (warningMessage.back() != '\n') warningMessage += '\n';
		}
		LogManager::emitWarning(std::move(warningMessage));
	}

	if(runMode == RunMode::FromConfig)
	{
		LogManager::emit("===================================================\n");
		LogManager::emit("Reading configuration and initializing landscape...\n");
		LogManager::emit("===================================================\n");


		json landscapeMapParams = readConfigFile(inputConfigPath / "landscape_map_params.json");
		
		myLandscape = Landscape::createInstance(landscapeMapParams["landscape"]["mapConfig"]["simulationType"]);
	}
	else
	{
		LogManager::emit("============================================\n");
		LogManager::emit("Reading checkpoint and resuming landscape...\n");
		LogManager::emit("============================================\n\n");


		bool isBinaryCheckpoint = (runMode == RunMode::FromBinaryCheckpoint);

		auto result = existsCheckpoint(inputConfigPath / "checkpoint", isBinaryCheckpoint);

		if(!result.first)
		{
			throwLineInfoException("The checkpoint file does not exist or is not a valid file");
		}

		std::ifstream ifs;
		if (isBinaryCheckpoint)
		{
			ifs.open(result.second, std::ios::binary);
		}
		else
		{
			ifs.open(result.second);
		}

		if (!ifs)
		{
			throwLineInfoException("Error: Could not open checkpoint file '" + result.second.string() + "'.");
		}

		if(isBinaryCheckpoint)
		{
			boost::archive::binary_iarchive ia(ifs);
			ia & myLandscape;
		}
		else
		{
			ifs.imbue(std::locale(ifs.getloc(), new NonFiniteNumGet));
			boost::archive::text_iarchive ia(ifs);
			ia & myLandscape;
		}

		ifs.close();
	}

	myLandscape->init(inputConfigPath, outputFolderPath, (runMode != RunMode::FromConfig));


	LogManager::emit("DONE\n\n");

	LogManager::emit("======================\n");
	LogManager::emit("Running simulation ...\n");
	LogManager::emit("======================\n\n");

	myLandscape->evolveLandscape();

	LogManager::emit("DONE\n");

	LogManager::emit("Result folder: " + myLandscape->getResultFolder().string() + "\n", true);

	delete myLandscape;
}
