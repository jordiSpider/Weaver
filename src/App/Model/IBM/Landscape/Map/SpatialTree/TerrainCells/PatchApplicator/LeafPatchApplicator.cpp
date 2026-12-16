#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/LeafPatchApplicator.h"
#include "Misc/SerializationTrace.h"

#include "App/Model/IBM/Landscape/Map/TerrainCells/TerrainCell.h"
#include "App/Model/IBM/Landscape/Map/MapWorld.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/BranchTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/BranchPatchApplicator.h"


using namespace std;



LeafPatchApplicator::LeafPatchApplicator()
{

}

LeafPatchApplicator::LeafPatchApplicator(TerrainCell* cell, MoistureSource* const moistureBaseSource)
    : SpatialTreePatchApplicator(cell, new CellMoisture(moistureBaseSource, 0u), new CellObstacle(0u), new CellHabitatDomain(0u))
{

}


LeafPatchApplicator::~LeafPatchApplicator()
{
    
}


const CellMoisture& LeafPatchApplicator::getCellMoisture() const
{
    return static_cast<const CellMoisture&>(PatchApplicator::getCellMoisture());
}

CellMoisture& LeafPatchApplicator::getMutableCellMoisture()
{
    return static_cast<CellMoisture&>(PatchApplicator::getMutableCellMoisture());
}

const CellResource& LeafPatchApplicator::getCellResource(const size_t resourceSpeciesId) const
{
    return static_cast<const CellResource&>(PatchApplicator::getCellResource(resourceSpeciesId));
}

CellResource& LeafPatchApplicator::getMutableCellResource(const size_t resourceSpeciesId)
{
    return static_cast<CellResource&>(PatchApplicator::getMutableCellResource(resourceSpeciesId));
}

const CellObstacle& LeafPatchApplicator::getCellObstacle() const
{
    return static_cast<const CellObstacle&>(PatchApplicator::getCellObstacle());
}

CellObstacle& LeafPatchApplicator::getMutableCellObstacle()
{
    return static_cast<CellObstacle&>(PatchApplicator::getMutableCellObstacle());
}

const CellHabitatDomain& LeafPatchApplicator::getCellHabitatDomain() const
{
    return static_cast<const CellHabitatDomain&>(PatchApplicator::getCellHabitatDomain());
}

CellHabitatDomain& LeafPatchApplicator::getMutableCellHabitatDomain()
{
    return static_cast<CellHabitatDomain&>(PatchApplicator::getMutableCellHabitatDomain());
}


void LeafPatchApplicator::addResourceSpecies(MapWorld* const landscape, vector<vector<vector<CellResource*>>>& landscapeResources, ResourceSpecies& resourceSpecies, ResourceSource* const resourceBaseSource)
{
    CellResource* newResource = new CellResource(landscape, owner, 0u, resourceSpecies, resourceBaseSource);

    cellResources.push_back(newResource);
    
    landscapeResources[owner->getPosition().get(Axis::X)][owner->getPosition().get(Axis::Y)].push_back(newResource);
}





pair<bool, bool> LeafPatchApplicator::applyPatch(MapWorld* const landscape, const Patch &patch)
{
    if(canApplyFullCoverage(patch))
    {
        auto coverage = patch.checkCoverage(owner->getEffectiveArea());

        if(coverage >= Coverage::Over50Percent)
        {
            applySource(landscape, patch.getSource(), patch.getPriority());
            return make_pair(true, true);
        }
    }

    return make_pair(false, false);
}


pair<bool, bool> LeafPatchApplicator::applyPartialCoveragePatch(MapWorld* const landscape, const Patch &patch)
{
    return applyPatch(landscape, patch);
}


void LeafPatchApplicator::applySource(MapWorld* const landscape, const PathSource &source, const size_t newPatchPriority)
{
    setCellElement(landscape, source, newPatchPriority);

    if(static_cast<SpatialTreeTerrainCell*>(owner)->getParent() != nullptr)
    {
        static_cast<BranchPatchApplicator&>(static_cast<SpatialTreeTerrainCell*>(owner)->getMutableParent()->getMutablePatchApplicator()).applyUp(source);
    }
}


void LeafPatchApplicator::applyDown(MapWorld* const landscape, const PathSource &source, const size_t newPatchPriority)
{
    setCellElement(landscape, source, newPatchPriority);
}



void LeafPatchApplicator::setCellMoisture(MapWorld* const, const MoistureSource &source, const size_t newMoisturePatchPriority)
{
    getMutableCellMoisture().applySource(&source, newMoisturePatchPriority, owner->getSize());
}


void LeafPatchApplicator::setCellResource(MapWorld* const landscape, const ResourceSource &source, const size_t newResourcePatchPriority)
{
    getMutableCellResource(source.getResourceSpeciesId()).applySource(landscape, &source, newResourcePatchPriority);
}


void LeafPatchApplicator::registerResources(vector<vector<vector<CellResource*>>>& landscapeResources)
{
    size_t x = owner->getPosition().get(Axis::X);
	size_t y = owner->getPosition().get(Axis::Y);

    for(size_t resourceSpeciesId = 0; resourceSpeciesId < getNumberOfResources(); resourceSpeciesId++)
    {
        landscapeResources[x][y][resourceSpeciesId] = &getMutableCellResource(resourceSpeciesId);
    }
}


void LeafPatchApplicator::setCellObstacle(MapWorld* const, const ObstacleSource&, const size_t newObstaclePatchPriority)
{
    getMutableCellObstacle().applySource(newObstaclePatchPriority);
}


void LeafPatchApplicator::setCellHabitatDomain(MapWorld* const, const HabitatDomainSource &source, const size_t newHabitatDomainPatchPriority)
{
    getMutableCellHabitatDomain().applySource(source, newHabitatDomainPatchPriority);
}

BOOST_CLASS_EXPORT_IMPLEMENT(LeafPatchApplicator)

template <class Archive>
void LeafPatchApplicator::serialize(Archive &ar, const unsigned int) {
    WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<SpatialTreePatchApplicator>(*this));
}

// Specialisation
template void LeafPatchApplicator::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void LeafPatchApplicator::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void LeafPatchApplicator::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void LeafPatchApplicator::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
