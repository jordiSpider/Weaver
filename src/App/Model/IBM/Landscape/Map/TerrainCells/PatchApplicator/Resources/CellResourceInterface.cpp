
#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Resources/CellResourceInterface.h"
#include "Misc/SerializationTrace.h"

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Feeding/PredationContext.h"

#include <cmath>

using namespace std;



CellResourceInterface::CellResourceInterface()
    : AvailableResource(), CellElement()
{
	
}


CellResourceInterface::CellResourceInterface(id_type id, TerrainCell* terrainCell, const size_t newResourcePatchPriority, ResourceSpecies& resourceSpecies)
    : AvailableResource(id, &resourceSpecies, terrainCell), CellElement(newResourcePatchPriority), signature(getSpecies()->getResourceSpeciesId())
{
	
}


CellResourceInterface::~CellResourceInterface()
{

}


bool CellResourceInterface::isHunting() const 
{ 
	return false; 
}

const ResourceSpecies* CellResourceInterface::getSpecies() const 
{ 
	return static_cast<const ResourceSpecies*>(Edible::getSpecies()); 
}

size_t CellResourceInterface::getResourceSpeciesIndex() const
{
	return getSpecies()->getResourceSpeciesId();
}

ResourceSpecies* CellResourceInterface::getMutableSpecies() 
{ 
	return static_cast<ResourceSpecies*>(Edible::getMutableSpecies()); 
}

PreciseDouble CellResourceInterface::getVoracity() const 
{ 
	return 0.0; 
}

DryMass CellResourceInterface::turnIntoDryMass(const DryMass &targetDryMass, const PreciseDouble& predatorRemainingVoracity) const
{
	return DryMass(fmin(predatorRemainingVoracity, targetDryMass.getValue()));
}

DryMass CellResourceInterface::calculateAvailableDryMass(bool fullCoverage, const PointContinuous& position, const PreciseDouble& radius) const
{
	return calculateDryMassAvailable(fullCoverage, &position, radius);
}

void CellResourceInterface::onPredated(const DryMass& mass, bool fullCoverage, const PointContinuous& position,
	const PreciseDouble& radius, const PredationContext& context)
{
	substractBiomass(mass, fullCoverage, position, radius, context.competitionAmongResourceSpecies);
}

BOOST_SERIALIZATION_ASSUME_ABSTRACT(CellResourceInterface)

template <class Archive>
void CellResourceInterface::serialize(Archive &ar, const unsigned int) {
	WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<Edible>(*this));
	WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<CellElement>(*this));

	WEAVER_SERIALIZE_FIELD(ar, signature);
}

// // Specialisation
template void CellResourceInterface::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void CellResourceInterface::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void CellResourceInterface::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void CellResourceInterface::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
