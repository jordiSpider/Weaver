#include "App/Model/IBM/Landscape/Map/TerrainCells/PatchApplicator/Resources/CellResource.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/TerrainCell.h"
#include "Misc/SerializationTrace.h"

#include "App/Model/IBM/Landscape/Map/MapWorld.h"
#include "App/Model/IBM/Landscape/Map/Map.h"
#include "Misc/LogManager.h"

using namespace std;



CellResource::CellResource()
	: CellResourceInterface()
{
	
}

CellResource::CellResource(MapWorld* const landscape, TerrainCell* terrainCell, const size_t newResourcePatchPriority, ResourceSpecies& resourceSpecies, ResourceSource* const newResourceSource)
	: CellResourceInterface(landscape->generateEdibleId(), terrainCell, newResourcePatchPriority, resourceSpecies),
	  growthBuildingBlock(this, &resourceSpecies.getMutableGrowthBuildingBlock(), newResourceSource)
{
	landscape->generateResourceId();
}

CellResource::~CellResource()
{

}

const CellResourceGrowth& CellResource::getGrowthBuildingBlock() const
{
	return growthBuildingBlock;
}

CellResourceGrowth& CellResource::getMutableGrowthBuildingBlock()
{
	return growthBuildingBlock;
}

void CellResource::update()
{
	
}

void CellResource::applySource(MapWorld* const landscape, const ResourceSource* const source, const size_t resourcePatchPriority)
{
	setPatchPriority(resourcePatchPriority);


	getMutableGrowthBuildingBlock().applySource(landscape->getCompetitionAmongResourceSpecies(), source);
}

void CellResource::growth(MapWorld* const landscape)
{
	const WetMass excess = getMutableGrowthBuildingBlock().growth(
		landscape, getTerrainCell()->getPatchApplicator().getCellMoisture().getMoisture(),
		getTerrainCell()->getPatchApplicator().getCellMoisture().getTemperature()
	);


	if(getGrowthBuildingBlock().getSource().getPatchSpread() && excess > 0.0)
	{
		spread(landscape, excess);
	}
}

void CellResource::spread(MapWorld* const landscape, const WetMass& massToSpread)
{
	#ifdef DEBUG
	if constexpr(DIMENSIONS == 3u)
	{
		throwLineInfoException("No 3D implementation");
	}
    #endif


	const vector<TerrainCell*> neighbours = landscape->getMap()->getAdjacentCellsAtSameResolution(*getMutableTerrainCell());


	const WetMass massPerNeighbour(massToSpread.getValue() / static_cast<double>(DIMENSIONS * 2));


	for(TerrainCell* neighbour : neighbours)
    {
		CellResource* resource = &static_cast<CellResource&>(neighbour->getMutablePatchApplicator().getMutableCellResource(getSpecies()->getResourceSpeciesId()));

		if(resource->getGrowthBuildingBlock().getSource().getPatchSpread())
		{
			resource->addBiomass(landscape, massPerNeighbour, landscape->getCompetitionAmongResourceSpecies());
		}
	}
}

void CellResource::addBiomass(MapWorld* const landscape, const WetMass& addedMass, const bool competitionAmongResourceSpecies) 
{ 
	const WetMass excess = getMutableGrowthBuildingBlock().addBiomass(addedMass, competitionAmongResourceSpecies);

	if(excess > 0.0)
	{
		spread(landscape, excess);
	}
};

void CellResource::deserializeCellResource(std::vector<std::pair<size_t, ResourceSource*>>& appliedResource)
{
	bool found = false;

    for(size_t i = 0; i < appliedResource.size() && !found; i++)
    {
        if(getPatchPriority() == appliedResource[i].first)
        {
			getMutableGrowthBuildingBlock().setResourceSource(appliedResource[i].second);
            found = true;
        }
    }
}



DryMass CellResource::calculateDryMassAvailable(const bool fullCoverage, const PointContinuous* const sourcePosition, const PreciseDouble& radius) const
{
	if(getGrowthBuildingBlock().getCurrentTotalWetMass() > 0.0)
	{
		PreciseDouble coveragePercent;
				
		if(fullCoverage) {
			coveragePercent = 1.0;
		}
		else {
			coveragePercent = Geometry::calculateCoveragePercentBySphere(getTerrainCell()->getEffectiveArea(), *sourcePosition, radius);
		}

		DryMass dryMassAvailable(WetMass((getGrowthBuildingBlock().getCurrentTotalWetMass() - getGrowthBuildingBlock().getMinimumEdibleBiomass()).getValue() * coveragePercent), getSpecies()->getGrowthBuildingBlock().getConversionToWetMass(getGrowthBuildingBlock().getInstar()));
		dryMassAvailable = DryMass(fmax(0.0, dryMassAvailable.getValue()));

		return dryMassAvailable;
	}
	else
	{
		return DryMass(0.0);
	}
}


void CellResource::setSpeciesGrowth(SpeciesGrowth* newSpeciesGrowth)
{
	growthBuildingBlock.setSpeciesGrowth(newSpeciesGrowth);
}


void CellResource::substractBiomass(const DryMass& dryMassToBeSubstracted, bool, const PointContinuous &, const PreciseDouble &, const bool competitionAmongResourceSpecies)
{
	getMutableGrowthBuildingBlock().substractBiomass(dryMassToBeSubstracted, competitionAmongResourceSpecies);
	getMutableTerrainCell()->propagateResourceBiomassSubtraction(getSpecies()->getResourceSpeciesId(), dryMassToBeSubstracted);
}

void CellResource::substractBiomassDown(const DryMass& dryMassToBeSubstracted, const bool, const PointContinuous &, const PreciseDouble &, const bool competitionAmongResourceSpecies)
{
	getMutableGrowthBuildingBlock().substractBiomass(dryMassToBeSubstracted, competitionAmongResourceSpecies);
}




BOOST_CLASS_EXPORT(CellResource)

template <class Archive>
void CellResource::serialize(Archive &ar, const unsigned int) {
	WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<CellResourceInterface>(*this));

	WEAVER_SERIALIZE_FIELD(ar, growthBuildingBlock);

	if (Archive::is_loading::value)
	{
        growthBuildingBlock.setOwner(this);
    }
}

// Specialisation
template void CellResource::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void CellResource::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void CellResource::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void CellResource::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
