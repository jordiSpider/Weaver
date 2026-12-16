#pragma once

#include <filesystem>

#include "Exceptions/LineInfoException.h"
#include "Misc/Utilities.h"

namespace landscape_detail {

template <typename Callback>
void forEachJsonConfig(const std::filesystem::path& folder, bool periodInError, Callback&& callback)
{
	if (!std::filesystem::exists(folder) || !std::filesystem::is_directory(folder))
	{
		throwLineInfoException("Error: The specified path \"" + folder.string() + "\" does not exist or it is not a directory" + (periodInError ? "." : ""));
	}

	for (const auto& entry : std::filesystem::directory_iterator(folder))
	{
		if (entry.path().extension() == ".json")
		{
			auto config = readConfigFile(entry.path());
			callback(entry.path(), config);
		}
	}
}

}
