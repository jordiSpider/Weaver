#ifndef FEEDING_PREFERENCES_H_
#define FEEDING_PREFERENCES_H_

#include "App/Model/IBM/Landscape/LivingBeings/Core/SpeciesId.h"
#include "Misc/SerializationTrace.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/Instar.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/OntogeneticLink.h"
#include "Misc/CustomIndexedVector.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/RingBuffer.h"

class FeedingPreferences
{
public:
	using Links = CustomIndexedVector<SpeciesId, CustomIndexedVector<Instar, OntogeneticLink>>;
	using Masses = CustomIndexedVector<SpeciesId, CustomIndexedVector<Instar, DryMass>>;

	void initialize(const Links& links, size_t memoryDepth);
	void changeInstar(const Links& previousLinks, const Links& currentLinks);
	void recordIngestion(const Links& links, const Masses& assimilatedBySpecies, const DryMass& assimilated,
		const Masses& eatenBySpecies, const DryMass& eaten, bool assessResourceQuality, const PreciseDouble& experienceInfluence);

	const PreciseDouble& getPreference(const SpeciesId& speciesId, const Instar& instar) const;
	PreciseDouble getMeanExperience(const SpeciesId& speciesId, const Instar& instar) const;

	template <class Archive>
	void serializeFields(Archive& ar)
	{
		WEAVER_SERIALIZE_FIELD(ar, experienceBuffer);
		WEAVER_SERIALIZE_FIELD(ar, preferences);
	}

private:
	CustomIndexedVector<SpeciesId, CustomIndexedVector<Instar, RingBuffer<PreciseDouble>>> experienceBuffer;
	CustomIndexedVector<SpeciesId, CustomIndexedVector<Instar, PreciseDouble>> preferences;
};

#endif
