#include <algorithm>
#include <vector>

#include <gtest/gtest.h>

#include "App/Model/IBM/Maths/Random.h"

TEST(RandomTests, RandomIndexUsesPortableMersenneTwisterMapping)
{
	Random::initRandomGenerator(5489u);

	EXPECT_EQ(Random::randomIndex(10), 4u);
}

TEST(RandomTests, UniformDoublesStayWithinHalfOpenRanges)
{
	Random::initRandomGenerator(5489u);

	for(size_t i = 0; i < 128; ++i)
	{
		const double unitValue = Random::randomUniform().getValue();
		const double rangedValue = Random::randomDoubleInRange(PreciseDouble(-3.0), PreciseDouble(2.0)).getValue();

		EXPECT_GE(unitValue, 0.0);
		EXPECT_LT(unitValue, 1.0);
		EXPECT_GE(rangedValue, -3.0);
		EXPECT_LT(rangedValue, 2.0);
	}
}

TEST(RandomTests, ShufflePreservesElements)
{
	Random::initRandomGenerator(5489u);
	std::vector<int> values{1, 2, 3, 4, 5};

	Random::shuffleVector(values);
	std::sort(values.begin(), values.end());

	EXPECT_EQ(values, (std::vector<int>{1, 2, 3, 4, 5}));
}

TEST(RandomTests, RouletteSelectionNeverSelectsZeroWeightItems)
{
	Random::initRandomGenerator(5489u);
	std::vector<size_t> selection;

	Random::rouletteSelection(selection, {0.0, 1.0, 0.0}, 8);

	ASSERT_EQ(selection.size(), 8u);
	EXPECT_TRUE(std::all_of(selection.begin(), selection.end(), [](size_t index) {
		return index == 1;
	}));
}

TEST(RandomTests, RouletteSelectionRejectsInvalidWeights)
{
	std::vector<size_t> selection;

	EXPECT_THROW(Random::rouletteSelection(selection, {0.5, -0.5}, 1), LineInfoException);
}
