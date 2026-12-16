
#include "Misc/PathUtils.h"

#include <cstdlib>
#include <stdexcept>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif


using namespace std;
namespace fs = std::filesystem;



fs::path getDefaultOutputFolderPath() {
	#ifdef _WIN32
		char* buffer = nullptr;
		size_t len = 0;
		if (_dupenv_s(&buffer, &len, "USERPROFILE") == 0 && buffer != nullptr) {
			fs::path home(buffer);
			free(buffer);
			return home / "Documents" / WEAVER_PROGRAM_NAME
				/ WEAVER_PROGRAM_VERSION_DISPLAY / WEAVER_PROGRAM_EDITION / "output";
		}
		throw std::runtime_error("USERPROFILE environment variable not found.");
	#else
		return fs::path(std::getenv("HOME")) / "Documents" / WEAVER_PROGRAM_NAME
			/ WEAVER_PROGRAM_VERSION_DISPLAY / WEAVER_PROGRAM_EDITION / "output";
	#endif
}

fs::path resolvePath(const fs::path& path) {
	fs::path pathToResolve = path;

#ifndef _WIN32
	const string pathString = path.string();
	if (pathString == "~" || pathString.rfind("~/", 0) == 0) {
		const char* home = std::getenv("HOME");
		if (home == nullptr || home[0] == '\0') {
			throw std::runtime_error("HOME environment variable not found while expanding '~'.");
		}

		pathToResolve = fs::path(home);
		if (pathString.size() > 2) {
			pathToResolve /= pathString.substr(2);
		}
	}
#endif

	return fs::weakly_canonical(pathToResolve);
}

#ifdef _WIN32
string getEnvSafe(const char* varName) {
	char* buffer = nullptr;
	size_t size = 0;
	if (_dupenv_s(&buffer, &size, varName) == 0 && buffer != nullptr) {
		string result(buffer);
		free(buffer);  // liberar memoria asignada por _dupenv_s
		return result;
	}
	return "";
}
#endif
