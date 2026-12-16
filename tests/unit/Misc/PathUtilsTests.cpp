#include <cstdlib>
#include <filesystem>

#include <gtest/gtest.h>

#include "Misc/PathUtils.h"

#ifndef _WIN32
TEST(PathUtilsTests, ExpandsTildeToHomeDirectory)
{
	const char* home = std::getenv("HOME");
	ASSERT_NE(home, nullptr);

	const std::filesystem::path homePath(home);
	EXPECT_EQ(resolvePath("~"), std::filesystem::weakly_canonical(homePath));
	EXPECT_EQ(resolvePath("~/config"), std::filesystem::weakly_canonical(homePath / "config"));
}
#endif
