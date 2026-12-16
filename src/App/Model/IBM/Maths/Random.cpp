/**
 * @file Random.cpp
 * @brief Defines functions for generating random numbers within specified ranges.
 * @author jrbcast
 */

#include "App/Model/IBM/Maths/Random.h"

#include <cstdint>

using namespace std;

namespace
{
constexpr double DoubleUnitScale = 1.0 / 9007199254740992.0;

std::uint64_t nextRandom64(std::mt19937& engine)
{
	return (static_cast<std::uint64_t>(engine()) << 32) | static_cast<std::uint32_t>(engine());
}

std::uint64_t randomBelow(std::mt19937& engine, std::uint64_t upperBound)
{
	if(upperBound == 0)
	{
		return nextRandom64(engine);
	}

	const std::uint64_t threshold = (std::uint64_t{0} - upperBound) % upperBound;
	while(true)
	{
		const std::uint64_t value = nextRandom64(engine);
		if(value >= threshold)
		{
			return value % upperBound;
		}
	}
}

double randomUnit(std::mt19937_64& engine)
{
	return static_cast<double>(engine() >> 11) * DoubleUnitScale;
}

double randomUnit(std::mt19937& engine)
{
	return static_cast<double>(nextRandom64(engine) >> 11) * DoubleUnitScale;
}

double randomRealInRange(std::mt19937_64& engine, double lowerBound, double upperBound)
{
	const double value = std::fma(randomUnit(engine), upperBound - lowerBound, lowerBound);
	return value < upperBound ? value : std::nextafter(upperBound, lowerBound);
}
}

bool Random::hasBeenInitialized = false;
unsigned int Random::masterSeed = 0;
std::atomic<unsigned int> Random::seedOffset{0};


void Random::initRandomGenerator(unsigned int seed)
{
	// Make sure this only initializes once
	if ( !hasBeenInitialized )
	{
		masterSeed = seed;
        seedOffset.store(0, std::memory_order_relaxed);
        hasBeenInitialized = true;
        
		// Force initialization in the main thread
        getEngine();
        getEngine64();
	}
}

std::mt19937& Random::getEngine() {
	// thread_local initializes the first time this thread calls the function
    thread_local std::mt19937 tls_rng([]() {
        // fetch_add garantizes that each thread gets a unique sequential number without locks
        unsigned int offset = seedOffset.fetch_add(1, std::memory_order_relaxed);
        return masterSeed + offset;
    }());
    
    return tls_rng;
}

std::mt19937_64& Random::getEngine64() {
	// thread_local initializes the first time this thread calls the function
    thread_local std::mt19937_64 tls_rng_64([]() {
		// Add an arbitrary extra offset to separate the sequence from the 32-bit one
        unsigned int offset = seedOffset.fetch_add(1, std::memory_order_relaxed);
        return masterSeed + offset + 10000; 
    }());
    
    return tls_rng_64;
}

PreciseDouble Random::randomDoubleInRange(const PreciseDouble& min, const PreciseDouble& max)
{
	return PreciseDouble(randomRealInRange(getEngine64(), min.getValue(), max.getValue()));
}

int Random::randomIntegerInRange(int min, int max)
{
	const std::int64_t lowerBound = min;
	const std::uint64_t range = static_cast<std::uint64_t>(static_cast<std::int64_t>(max) - lowerBound) + 1;
	return static_cast<int>(lowerBound + static_cast<std::int64_t>(randomBelow(getEngine(), range)));
}

TimeStep Random::randomTimeStepInRange(TimeStep min, TimeStep max)
{
	const std::uint64_t lowerBound = min.getValue();
	const std::uint64_t range = static_cast<std::uint64_t>(max.getValue()) - lowerBound + 1;
	return TimeStep(static_cast<unsigned int>(lowerBound + randomBelow(getEngine(), range)));
}

PreciseDouble Random::randomUniform(const PreciseDouble& min, const PreciseDouble& max) {
	return PreciseDouble(randomRealInRange(getEngine64(), min.getValue(), (max - PreciseDouble::EPS).getValue()));
}

PreciseDouble Random::randomUniform() {
	return PreciseDouble(randomRealInRange(getEngine64(), 0.0, 1.0 - PreciseDouble::EPS));
}

size_t Random::randomIndex(const size_t &size) {
	if(size <= 0) {
		throwLineInfoException("'size' must be greater than 0");
	}

	return static_cast<size_t>(randomBelow(getEngine(), static_cast<uint64_t>(size)));
}

void Random::createIndicesVector(vector<size_t>& indicesVector, size_t size)
{
	indicesVector.clear();
	indicesVector.resize(size);

	iota(indicesVector.begin(), indicesVector.end(), 0u);

	Random::shuffle(indicesVector.begin(), indicesVector.end());
}

void Random::createUniqueIndicesVector(vector<size_t>& uniqueIndices, size_t initialIndex, size_t finalIndex, size_t numberOfIndices)
{
	if(finalIndex - initialIndex < numberOfIndices)
	{
		throwLineInfoException("Error: The range of values is less than the number of indices.");
	}

	vector<size_t> indices(finalIndex - initialIndex);
    // Inicializar con valores consecutivos
    iota(indices.begin(), indices.end(), initialIndex);

	Random::shuffle(indices.begin(), indices.end());

	uniqueIndices.clear();
	uniqueIndices.insert(uniqueIndices.end(), indices.begin(), indices.begin() + static_cast<std::ptrdiff_t>(numberOfIndices));
}

void Random::rouletteSelection(vector<size_t>& selection, const vector<double>& probabilities, const size_t numberOfElements)
{
	selection.clear();
	selection.reserve(numberOfElements);
	if(probabilities.empty())
	{
		selection.assign(numberOfElements, 0);
		return;
	}

	vector<double> cumulativeProbabilities(probabilities.size());
	double totalProbability = 0.0;
	for(size_t i = 0; i < probabilities.size(); ++i)
	{
		if(!std::isfinite(probabilities[i]) || probabilities[i] < 0.0)
		{
			throwLineInfoException("Roulette-selection weights must be finite and non-negative.");
		}

		totalProbability += probabilities[i];
		if(!std::isfinite(totalProbability))
		{
			throwLineInfoException("The total roulette-selection weight must be finite.");
		}

		cumulativeProbabilities[i] = totalProbability;
	}

	for(size_t i = 0; i < numberOfElements; ++i)
	{
		if(totalProbability <= 0.0)
		{
			selection.push_back(randomBelow(getEngine(), probabilities.size()));
			continue;
		}

		double value = randomUnit(getEngine()) * totalProbability;
		if(value >= totalProbability)
		{
			value = std::nextafter(totalProbability, 0.0);
		}
		const auto selected = upper_bound(cumulativeProbabilities.begin(), cumulativeProbabilities.end(), value);
		selection.push_back(selected == cumulativeProbabilities.end()
			? probabilities.size() - 1
			: static_cast<size_t>(distance(cumulativeProbabilities.begin(), selected)));
	}
}
