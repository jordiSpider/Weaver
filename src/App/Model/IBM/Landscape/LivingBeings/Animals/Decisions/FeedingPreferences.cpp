#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/FeedingPreferences.h"

void FeedingPreferences::initialize(const Links& links, size_t memoryDepth)
{
	experienceBuffer.clear();
	preferences.clear();
	experienceBuffer.resize(links.size());
	preferences.resize(links.size());

	for (size_t speciesId = 0; speciesId < links.size(); ++speciesId)
	{
		experienceBuffer[speciesId].resize(links[speciesId].size());
		preferences[speciesId].resize(links[speciesId].size());
		for (size_t instar = 0; instar < links[speciesId].size(); ++instar)
		{
			experienceBuffer[speciesId][instar] = RingBuffer<PreciseDouble>(memoryDepth, 0.0);
			preferences[speciesId][instar] = links[speciesId][instar].getPreference();
		}
	}
}

void FeedingPreferences::changeInstar(const Links& previousLinks, const Links& currentLinks)
{
	for (size_t speciesId = 0; speciesId < preferences.size(); ++speciesId)
	{
		for (size_t instar = 0; instar < preferences[speciesId].size(); ++instar)
		{
			if (previousLinks[speciesId][instar].getPreference() != currentLinks[speciesId][instar].getPreference())
			{
				experienceBuffer[speciesId][instar].clear();
				preferences[speciesId][instar] = currentLinks[speciesId][instar].getPreference();
			}
		}
	}
}

void FeedingPreferences::recordIngestion(const Links& links, const Masses& assimilatedBySpecies, const DryMass& assimilated,
	const Masses& eatenBySpecies, const DryMass& eaten, bool assessResourceQuality, const PreciseDouble& experienceInfluence)
{
	for (size_t speciesId = 0; speciesId < preferences.size(); ++speciesId)
	{
		for (size_t instar = 0; instar < preferences[speciesId].size(); ++instar)
		{
			PreciseDouble experience;
			if (eaten.getValue() > 0.0)
			{
				if (assessResourceQuality)
					experience = assimilatedBySpecies[speciesId][instar].getValue() / assimilated.getValue();
				else
					experience = eatenBySpecies[speciesId][instar].getValue() / eaten.getValue();
			}
			else
				experience = 0.0;

			experienceBuffer[speciesId][instar].push(experience);
			preferences[speciesId][instar] = experienceBuffer[speciesId][instar].calculateMean() * experienceInfluence
				+ links[speciesId][instar].getPreference() * (1.0 - experienceInfluence);
		}
	}
}

const PreciseDouble& FeedingPreferences::getPreference(const SpeciesId& speciesId, const Instar& instar) const
{
	return preferences[speciesId][instar];
}

PreciseDouble FeedingPreferences::getMeanExperience(const SpeciesId& speciesId, const Instar& instar) const
{
	return experienceBuffer[speciesId][instar].calculateMean();
}
