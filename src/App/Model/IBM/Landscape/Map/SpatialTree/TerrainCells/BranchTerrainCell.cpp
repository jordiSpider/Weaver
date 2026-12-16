

#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/BranchTerrainCell.h"
#include "Misc/SerializationTrace.h"

#include "App/Model/IBM/Landscape/Map/SpatialTree.h"
#include "App/Model/IBM/Landscape/LivingBeings/Search/EdibleSearchParams.h"
#include "App/Model/IBM/Landscape/Map/MapWorld.h"

using namespace std;
using json = nlohmann::json;
namespace bg = boost::geometry;
namespace fs = std::filesystem;



BranchTerrainCell::BranchTerrainCell()
    : SpatialTreeTerrainCell()
{

}

BranchTerrainCell::BranchTerrainCell(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, PointSpatialTree* const position, MoistureSource* const moistureBaseSource)
    : SpatialTreeTerrainCell(nullptr, position, cellSizes[position->getDepth()])
{
    setPatchApplicator(new BranchPatchApplicator(this, moistureBaseSource));

    generateChildren(cellSizes, mapDepth, moistureBaseSource);
}

BranchTerrainCell::BranchTerrainCell(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, BranchTerrainCell* const parentTerrainCell, PointSpatialTree* const position, MoistureSource* const moistureBaseSource)
    : SpatialTreeTerrainCell(parentTerrainCell, position, cellSizes[position->getDepth()])
{
    setPatchApplicator(new BranchPatchApplicator(this, moistureBaseSource));

    generateChildren(cellSizes, mapDepth, moistureBaseSource);
}


BranchTerrainCell::~BranchTerrainCell()
{
    for(auto& elem : childrenTerrainCells)
    {
        delete elem;
    }
}


void BranchTerrainCell::generateChildren(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, MoistureSource* const moistureBaseSource)
{
    unsigned int parentX = getPosition().get(Axis::X) * SpatialTree::numbreOfSubdivisions;
    unsigned int parentY = getPosition().get(Axis::Y) * SpatialTree::numbreOfSubdivisions;
    #if DIMENSIONS == 3
    unsigned int parentZ = getPosition().get(Axis::Z) * SpatialTree::numbreOfSubdivisions;
    #endif

    childrenTerrainCells.reserve(SpatialTree::numberOfChildren);
    #if DIMENSIONS == 3
    for(unsigned int Z = 0; Z < SpatialTree::numbreOfSubdivisions; Z++)
    {
    #endif
        for(unsigned int Y = 0; Y < SpatialTree::numbreOfSubdivisions; Y++)
        {
            for(unsigned int X = 0; X < SpatialTree::numbreOfSubdivisions; X++)
            {
                #if DIMENSIONS == 2
                vector<unsigned int> axisValues = {parentX + X, parentY + Y};
                #elif DIMENSIONS == 3
                vector<unsigned int> axisValues = {parentX + X, parentY + Y, parentZ + Z};
                #endif
                PointSpatialTree* childPosition = new PointSpatialTree(axisValues, getPosition().getDepth() + 1);
                
                if(childPosition->getDepth() == mapDepth-1)
                {
                    childrenTerrainCells.push_back(new LeafTerrainCell(cellSizes, this, childPosition, moistureBaseSource));
                }
                else
                {
                    childrenTerrainCells.push_back(new BranchTerrainCell(cellSizes, mapDepth, this, childPosition, moistureBaseSource));
                }
            }
        }
    #if DIMENSIONS == 3
    }
    #endif
}

void BranchTerrainCell::addAnimalSpecies(const AnimalSpecies& animalSpecies)
{
    TerrainCell::addAnimalSpecies(animalSpecies);

    for(const auto &child : getChildrenTerrainCells())
    {
        child->addAnimalSpecies(animalSpecies);
    }
}

void BranchTerrainCell::addResourceSpecies(MapWorld* const landscape, vector<vector<vector<CellResource*>>>& landscapeResources, ResourceSpecies& resourceSpecies, ResourceSource* const resourceBaseSource)
{
    for(const auto &child : getChildrenTerrainCells())
    {
        child->addResourceSpecies(landscape, landscapeResources, resourceSpecies, resourceBaseSource);
    }

    TerrainCell::addResourceSpecies(landscape, landscapeResources, resourceSpecies, resourceBaseSource);
}

const vector<SpatialTreeTerrainCell*>& BranchTerrainCell::getChildrenTerrainCells() const
{
    return childrenTerrainCells;
}

vector<SpatialTreeTerrainCell*>& BranchTerrainCell::getMutableChildrenTerrainCells()
{
    return childrenTerrainCells;
}

const SpatialTreeTerrainCell* BranchTerrainCell::getChildTerrainCell(const size_t childIndex) const
{
    return getChildrenTerrainCells()[childIndex];
}

SpatialTreeTerrainCell* BranchTerrainCell::getMutableChildTerrainCell(const size_t childIndex)
{
    return getMutableChildrenTerrainCells()[childIndex];
}

size_t BranchTerrainCell::calculateChildPositionOnVector(MapWorld* const landscape, const PointContinuous &childPos) const
{
    unsigned int depth = static_cast<const SpatialTree * const>(landscape->getMap())->getMapDepth()-1;

    return calculateChildPositionOnVector(PointSpatialTree(static_cast<const SpatialTree * const>(landscape->getMap())->obtainPointMap(childPos, depth).getAxisValues(), depth));
}

size_t BranchTerrainCell::calculateChildPositionOnVector(const PointSpatialTree &childPos) const
{
    size_t posOnVector = 0;

    const unsigned int depthDifference = childPos.getDepth() - getPosition().getDepth();

    for(unsigned char i = 0; i < DIMENSIONS; i++)
    {
        Axis axis = magic_enum::enum_cast<Axis>(i).value();
        posOnVector += ((childPos.get(axis) / static_cast<unsigned int>(displacementPower(1u, depthDifference-1))) % SpatialTree::numbreOfSubdivisions) * static_cast<unsigned int>(displacementPower(1u, i));
    }

    return posOnVector;
}

SpatialTreeTerrainCell* BranchTerrainCell::getCell(const PointSpatialTree &cellPos)
{
    if(cellPos == getPosition())
    {
        return this;
    }
    else
    {
        if(isChild(cellPos))
        {
            return getMutableChildTerrainCell(cellPos)->getCell(cellPos);
        }
        else
        {
            return getMutableParent()->getCell(cellPos);
        }
    }
}

bool BranchTerrainCell::isChild(const PointSpatialTree &childPos) const
{
    vector<unsigned int> axisValues(DIMENSIONS);

    const unsigned int depthDifference = childPos.getDepth() - getPosition().getDepth();

    if(depthDifference > 0)
    {
        for(unsigned char i = 0; i < DIMENSIONS; i++)
        {
            Axis axis = magic_enum::enum_cast<Axis>(i).value();
            axisValues[i] = childPos.get(axis) / static_cast<unsigned int>(displacementPower(1u, depthDifference));
        }

        bool result = (getPosition() == PointSpatialTree(axisValues, getPosition().getDepth()));

        return result;
    }
    else
    {
        return false;
    }
}

const SpatialTreeTerrainCell* BranchTerrainCell::getChildTerrainCell(const PointSpatialTree &cellPos) const
{
    #ifdef DEBUG
    if(!isChild(cellPos))
    {
        throwLineInfoException("The target cell is not a descendant of the current cell");
    }
    #endif

    const size_t childPosOnVector = calculateChildPositionOnVector(cellPos);
    return getChildTerrainCell(childPosOnVector);
}

SpatialTreeTerrainCell* BranchTerrainCell::getMutableChildTerrainCell(const PointSpatialTree &cellPos)
{
    #ifdef DEBUG
    if(!isChild(cellPos))
    {
        throwLineInfoException("The target cell is not a descendant of the current cell");
    }
    #endif

    const size_t childPosOnVector = calculateChildPositionOnVector(cellPos);
    return getMutableChildTerrainCell(childPosOnVector);
}

void BranchTerrainCell::update(const TimeStep& numberOfTimeSteps, unsigned int maxParallelDepth)
{
	unsigned int depth = static_cast<const PointSpatialTree&>(getPosition()).getDepth();

    if (depth >= maxParallelDepth)
    {
        std::array<size_t, SpatialTree::numberOfChildren> indexArray;
        Random::createIndicesArray<SpatialTree::numberOfChildren>(indexArray);

        for (const auto& index : indexArray)
        {
            getMutableChildTerrainCell(index)->update(numberOfTimeSteps, maxParallelDepth);
        }
    }
    else 
    {
        invoke_children_parallel(this, numberOfTimeSteps, maxParallelDepth, std::make_index_sequence<SpatialTree::numberOfChildren>{});
    }


    TerrainCell::update(numberOfTimeSteps, maxParallelDepth);
}



void BranchTerrainCell::obtainInhabitableTerrainCells(Map* const map)
{
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for (auto& child : getMutableChildrenTerrainCells())
        {
            child->obtainInhabitableTerrainCells(map);
        }
    }
}

bool BranchTerrainCell::isLeaf() const
{
    return false;
}



/****************/
/*    Animal    */
/****************/

void BranchTerrainCell::applyFunctionToAnimals(const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions, const PreciseDouble& animalBodySection) {
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for (auto& child : getMutableChildrenTerrainCells())
        {
            child->applyFunctionToAnimals(animalFunctions, animalBodySection);
        }
    }
}

void BranchTerrainCell::applyFunctionToAnimals(
            std::function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
            const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
            const PreciseDouble& animalBodySection
        ) {

    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for (auto& child : getMutableChildrenTerrainCells())
        {
            if (Geometry::fullCoveredBySphere(child->getEffectiveArea(), sourcePosition, radius))
            {
                child->applyFunctionToAnimals(animalFunctions, animalBodySection);
            }
            else
            {
                child->applyFunctionToAnimals(checker, sourcePosition, radius, animalFunctions, animalBodySection);
            }
        }
    }
}

void BranchTerrainCell::randomApplyFunctionToAnimals(const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions, const PreciseDouble& animalBodySection) {
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        std::array<size_t, SpatialTree::numberOfChildren> indexArray;
        Random::createIndicesArray<SpatialTree::numberOfChildren>(indexArray);

        for (const auto& index : indexArray)
        {
            getMutableChildTerrainCell(index)->randomApplyFunctionToAnimals(animalFunctions, animalBodySection);
        }
    }
}

void BranchTerrainCell::randomApplyFunctionToAnimals(
            std::function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
            const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
            const PreciseDouble& animalBodySection
        ) {

    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        std::array<size_t, SpatialTree::numberOfChildren> indexArray;
        Random::createIndicesArray<SpatialTree::numberOfChildren>(indexArray);

        for (const auto& index : indexArray)
        {
            auto child = getMutableChildTerrainCell(index);

            if (Geometry::fullCoveredBySphere(child->getEffectiveArea(), sourcePosition, radius))
            {
                child->randomApplyFunctionToAnimals(animalFunctions, animalBodySection);
            }
            else
            {
                child->randomApplyFunctionToAnimals(checker, sourcePosition, radius, animalFunctions, animalBodySection);
            }
        }
    }
}







void BranchTerrainCell::applyFunctionToEdibles(
    const vector<pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
    const vector<pair<const ResourceSearchParams&, ResourceFunctions>>& resourceFunctions,
    const PreciseDouble& animalBodySection
)
{
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for (auto& child : getMutableChildrenTerrainCells())
        {
            child->applyFunctionToEdibles(animalFunctions, resourceFunctions, animalBodySection);
        }
    }
}

void BranchTerrainCell::applyFunctionToEdibles(
    function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
    const vector<pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
    const vector<pair<const ResourceSearchParams&, ResourceFunctions>>& resourceFunctions,
    const PreciseDouble& animalBodySection
)
{
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for (auto& child : getMutableChildrenTerrainCells())
        {
            child->applyFunctionToEdibles(checker, sourcePosition, radius, animalFunctions, resourceFunctions, animalBodySection);
        }
    }
}


void BranchTerrainCell::registerCells(std::vector<TerrainCell*>& terrainCells, unsigned int numberOfCellsPerAxis)
{
    for(auto &child : getMutableChildrenTerrainCells())
    {
        child->registerCells(terrainCells, numberOfCellsPerAxis);
    }
}


void BranchTerrainCell::registerEdibles(vector<vector<vector<CellResource*>>>& landscapeResources, vector<AnimalNonStatistical*>& landscapeAnimals)
{
    for(auto &child : getMutableChildrenTerrainCells())
    {
        child->registerEdibles(landscapeResources, landscapeAnimals);
    }
}


void BranchTerrainCell::getRadiusTerrainCells(
    vector<CellValue>& bestEvaluations, const PointContinuous &sourcePosition, const PreciseDouble &radius, const size_t searchDepth, bool searchNeighborsWithFemales, bool searchNeighborsWithMales, const bool parentFullCoverage, AnimalNonStatistical* animalWhoIsEvaluating, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchEdibilityValueGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchPredationRiskGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchConspecificBiomassGlobal)
{
    if (!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        bool currentFullCoverage = parentFullCoverage;

        if (!currentFullCoverage)
        {
            currentFullCoverage = Geometry::fullCoveredBySphere(getEffectiveArea(), sourcePosition, radius);
        }


        for (auto& child : getMutableChildrenTerrainCells())
        {
            child->getRadiusTerrainCells(bestEvaluations, sourcePosition, radius, searchDepth, searchNeighborsWithFemales, searchNeighborsWithMales, currentFullCoverage, animalWhoIsEvaluating, maximumPatchEdibilityValueGlobal, maximumPatchPredationRiskGlobal, maximumPatchConspecificBiomassGlobal);
        }
    }
}

void BranchTerrainCell::deserializeSources(
        vector<pair<size_t, MoistureSource*>>& appliedMoisture,
        std::vector<vector<pair<size_t, ResourceSource*>>>& appliedResource
    )
{
    SpatialTreeTerrainCell::deserializeSources(appliedMoisture, appliedResource);

    for(auto &child : getMutableChildrenTerrainCells())
    {
        child->deserializeSources(appliedMoisture, appliedResource);
    }
}

void BranchTerrainCell::deserializeSpecies(std::vector<ResourceSpecies*>& existingResourceSpecies, std::vector<AnimalSpecies*>& existingAnimalSpecies)
{
    TerrainCell::deserializeSpecies(existingResourceSpecies, existingAnimalSpecies);

    for(auto &child : getMutableChildrenTerrainCells())
    {
        child->deserializeSpecies(existingResourceSpecies, existingAnimalSpecies);
    }
}


void BranchTerrainCell::saveResourceSpeciesSnapshot(ofstream &file, const ResourceSpecies* const &species) const
{
    for(const auto &child : getChildrenTerrainCells())
    {
        child->saveResourceSpeciesSnapshot(file, species);
    }

    TerrainCell::saveResourceSpeciesSnapshot(file, species);
}


void BranchTerrainCell::saveWaterSnapshot(ofstream &file) const
{
    if(!getPatchApplicator().getCellObstacle().isFullObstacle())
    {
        for(const auto &child : getChildrenTerrainCells())
        {
            child->saveWaterSnapshot(file);
        }

        TerrainCell::saveWaterSnapshot(file);
    }
}


BOOST_CLASS_EXPORT_IMPLEMENT(BranchTerrainCell)

template <class Archive>
void BranchTerrainCell::serialize(Archive &ar, const unsigned int) 
{
    WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<SpatialTreeTerrainCell>(*this));
    
    WEAVER_SERIALIZE_FIELD(ar, childrenTerrainCells);
    for(SpatialTreeTerrainCell*& newChildrenTerrainCell : childrenTerrainCells)
	{
        newChildrenTerrainCell->setParent(this);
    }
}

// Specialisation
template void BranchTerrainCell::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void BranchTerrainCell::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void BranchTerrainCell::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void BranchTerrainCell::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
