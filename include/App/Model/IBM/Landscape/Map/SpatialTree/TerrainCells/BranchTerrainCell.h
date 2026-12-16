/**
 * @file BranchTerrainCell.h
 * @brief Branch node implementation of a spatial tree terrain cell.
 *
 * This class represents internal nodes of the spatial tree. Branch cells
 * contain child cells (either branch or leaf) and manage hierarchical
 * traversal, animal insertion, radius-based queries, and resource/animal
 * propagation down the tree.
 */

#ifndef BRANCH_TERRAINCELL_H_
#define BRANCH_TERRAINCELL_H_


#include <vector>
#include <nlohmann/json.hpp>
#include <cmath>


#include <boost/serialization/export.hpp>
#include <boost/serialization/vector.hpp>


#include <tbb/parallel_invoke.h>


#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/SpatialTreeTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/Points/PointSpatialTree.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/Resources/BranchCellResource.h"
#include "App/Model/IBM/Landscape/Map/Points/Axis.h"
#include "Misc/Maths/OptimisedOperators.h"
#include "Exceptions/LineInfoException.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/LifeStage.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpeciesID.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/LeafTerrainCell.h"
#include "App/Model/IBM/Landscape/Map/SpatialTree/TerrainCells/PatchApplicator/BranchPatchApplicator.h"


/**
 * @class BranchTerrainCell
 * @ingroup weaver_landscape
 * @brief Represents an internal node (branch) of the spatial tree in the landscape.
 *
 * A BranchTerrainCell is a non-leaf node that contains child cells, which
 * can be either further branches or leaf cells. It is responsible for:
 * - Managing child cells and their positions in the spatial tree.
 * - Routing animals to the correct child for insertion or migration.
 * - Performing radius-based queries for animals and resources across children.
 * - Applying functions to animals and resources recursively (downward or upward).
 * - Deserializing moisture, resource, and species data for all children.
 * - Propagating updates for time steps to children.
 *
 * Branch cells are never leaves themselves; `isLeaf()` always returns false.
 */
class BranchTerrainCell : public SpatialTreeTerrainCell
{
protected:
    /// Vector storing pointers to all child terrain cells.
    std::vector<SpatialTreeTerrainCell*> childrenTerrainCells;

    /**
     * @brief Generate children for this branch cell.
     *
     * @param cellSizes Vector of sizes for each hierarchical division.
     * @param mapDepth Depth of the map/tree at this branch.
     * @param moistureBaseSource Pointer to the base moisture source.
     */
    void generateChildren(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, MoistureSource* const moistureBaseSource);

    /**
     * @brief Calculate the index of a child cell from a continuous position.
     *
     * @param landscape Pointer to the landscape.
     * @param childPos Continuous position to locate.
     * @return Index in the children vector corresponding to childPos.
     */
    size_t calculateChildPositionOnVector(MapWorld* const landscape, const PointContinuous &childPos) const;

    /**
     * @brief Calculate the index of a child cell from a spatial tree position.
     *
     * @param childPos Spatial tree position to locate.
     * @return Index in the children vector corresponding to childPos.
     */
    size_t calculateChildPositionOnVector(const PointSpatialTree &childPos) const;

public:
    /// Default constructor.
    BranchTerrainCell();

    /**
     * @brief Constructor with cell sizes, map depth, position, and moisture source.
     *
     * @param cellSizes Vector of hierarchical cell sizes.
     * @param mapDepth Depth of the spatial tree at this branch.
     * @param position Pointer to the spatial position.
     * @param moistureBaseSource Pointer to the base moisture source.
     */
    BranchTerrainCell(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, PointSpatialTree* const position, MoistureSource* const moistureBaseSource);
    
    /**
     * @brief Constructor with parent branch, cell sizes, map depth, position, and moisture source.
     *
     * @param cellSizes Vector of hierarchical cell sizes.
     * @param mapDepth Depth of the spatial tree at this branch.
     * @param parentTerrainCell Pointer to parent branch cell.
     * @param position Pointer to spatial position.
     * @param moistureBaseSource Pointer to base moisture source.
     */
    BranchTerrainCell(const std::vector<PreciseDouble>& cellSizes, const unsigned int& mapDepth, BranchTerrainCell* const parentTerrainCell, PointSpatialTree* const position, MoistureSource* const moistureBaseSource);
    
    BranchTerrainCell(const BranchTerrainCell&) = delete;
    BranchTerrainCell& operator=(const BranchTerrainCell&) = delete;
    BranchTerrainCell(BranchTerrainCell&&) = delete;
    BranchTerrainCell& operator=(BranchTerrainCell&&) = delete;

    /// Virtual destructor.
    virtual ~BranchTerrainCell();

    /// Get a const reference to the vector of children terrain cells.
    const std::vector<SpatialTreeTerrainCell*>& getChildrenTerrainCells() const;

    /// Get a mutable reference to the vector of children terrain cells.
    std::vector<SpatialTreeTerrainCell*>& getMutableChildrenTerrainCells();

    /// Get a const pointer to a child terrain cell by index.
    const SpatialTreeTerrainCell* getChildTerrainCell(const size_t childIndex) const;

    /// Get a mutable pointer to a child terrain cell by index.
    SpatialTreeTerrainCell* getMutableChildTerrainCell(const size_t childIndex);

    /// Get a const pointer to a child terrain cell by spatial position.
    const SpatialTreeTerrainCell* getChildTerrainCell(const PointSpatialTree &cellPos) const;

    /// Get a mutable pointer to a child terrain cell by spatial position.
    SpatialTreeTerrainCell* getMutableChildTerrainCell(const PointSpatialTree &cellPos);

    /// Deserialize moisture and resource sources for all children.
    void deserializeSources(
        std::vector<std::pair<size_t, MoistureSource*>>& appliedMoisture,
        std::vector<std::vector<std::pair<size_t, ResourceSource*>>>& appliedResource
    ) override;

    /// Deserialize species data for animals and resources.
    void deserializeSpecies(std::vector<ResourceSpecies*>& existingResourceSpecies, std::vector<AnimalSpecies*>& existingAnimalSpecies) override;

    /// Add an animal species to all children according to search parameters.
    void addAnimalSpecies(const AnimalSpecies& animalSpecies) override;
    
    /// Add a resource species to all children.
    void addResourceSpecies(MapWorld* const landscape, std::vector<std::vector<std::vector<CellResource*>>>& landscapeResources, ResourceSpecies& resourceSpecies, ResourceSource* const resourceBaseSource);

    /// Check if a given spatial position belongs to one of the children.
    bool isChild(const PointSpatialTree &childPos) const;

    /// Retrieve terrain cells within a radius for evaluation across children.
    void getRadiusTerrainCells(
        std::vector<CellValue>& bestEvaluations, const PointContinuous &sourcePosition, const PreciseDouble &radius, const size_t searchDepth, bool searchNeighborsWithFemales, bool searchNeighborsWithMales, const bool parentFullCoverage, AnimalNonStatistical* animalWhoIsEvaluating, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchEdibilityValueGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchPredationRiskGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchConspecificBiomassGlobal
    );

    void registerCells(std::vector<TerrainCell*>& terrainCells, unsigned int numberOfCellsPerAxis) override;

    /// Check if this node is a leaf (always false for branch).
    bool isLeaf() const;

    /// Register edibles and animals for all children.
    void registerEdibles(std::vector<std::vector<std::vector<CellResource*>>>& landscapeResources, std::vector<AnimalNonStatistical*>& landscapeAnimals);

    /** @name Upward traversal functions
     */
     ///@{
    /**
     * @brief Applies functions to animals in the cell matching search parameters.
     *
     * @param animalFunctions Vector of pairs of animal search parameters and functions to apply
     */
    void applyFunctionToAnimals(const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions, const PreciseDouble& animalBodySection) override;

    /**
     * @brief Applies functions to animals that satisfy a custom checker.
     *
     * @param checker Function to determine which animals to process
     * @param animalFunctions Vector of animal search parameters and functions to apply
     */
    void applyFunctionToAnimals(
        std::function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
        const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
        const PreciseDouble& animalBodySection
    ) override;

    /**
     * @brief Randomly applies functions to animals in the cell matching search parameters.
     *
     * @param animalFunctions Vector of pairs of animal search parameters and functions to apply
     */
    void randomApplyFunctionToAnimals(const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions, const PreciseDouble& animalBodySection) override;
    
    void randomApplyFunctionToAnimals(
        std::function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
        const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
        const PreciseDouble& animalBodySection
    ) override;
    ///@}

    /**
     * @brief Applies functions to all edible animals and resources.
     *
     * Overrides the base implementation. Functions are applied deterministically
     * to all animals and resources that match the provided search parameters.
     *
     * @param animalFunctions Vector of pairs containing animal search parameters
     *                        and the functions to apply.
     * @param resourceFunctions Vector of pairs containing resource search parameters
     *                          and the functions to apply.
     */
    void applyFunctionToEdibles(
        const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
        const std::vector<std::pair<const ResourceSearchParams&, ResourceFunctions>>& resourceFunctions,
        const PreciseDouble& animalBodySection
    ) override;

    /**
     * @brief Applies functions to edible animals and resources within a specific radius
     *        and optionally filtered by a custom checker.
     *
     * Overrides the base implementation. Functions are applied to all animals and resources
     * within the specified radius that satisfy the `checker` predicate.
     *
     * @param checker Function returning true for animals to be affected.
     * @param sourcePosition Center point for the radius check.
     * @param radius Radius around the source position to consider.
     * @param animalFunctions Vector of pairs containing animal search parameters
     *                        and the functions to apply.
     * @param resourceFunctions Vector of pairs containing resource search parameters
     *                          and the functions to apply.
     */
    void applyFunctionToEdibles(
        std::function<bool(Animal&)> checker, const PointContinuous& sourcePosition, const PreciseDouble& radius,
        const std::vector<std::pair<const AnimalSearchParams&, AnimalFunctions>>& animalFunctions,
        const std::vector<std::pair<const ResourceSearchParams&, ResourceFunctions>>& resourceFunctions,
        const PreciseDouble& animalBodySection
    ) override;

    /** @name Update the branch and propagate updates to children
     */
    ///@{
    /**
     * @brief Updates the state of the object over a given number of time steps.
     * 
     * This method overrides the base class update and applies the update logic
     * for the current object. Children are updated concurrently with
     * `tbb::parallel_invoke` while this cell's depth is below `maxParallelDepth`,
     * and one after another in random order from that depth on. The branch's own
     * update runs after all children finish.
     * 
     * @param numberOfTimeSteps The number of time steps to advance.
     * @param maxParallelDepth Tree depth from which children are no longer updated in parallel.
     */
    void update(const TimeStep& numberOfTimeSteps, unsigned int maxParallelDepth) override;
    ///@}

    /// Obtain all inhabitable terrain cells recursively.
    void obtainInhabitableTerrainCells(Map* const map) override;

    /// Retrieve a child cell by spatial position.
    virtual SpatialTreeTerrainCell* getCell(const PointSpatialTree &cellPos);

    /// Save resource species snapshot to file.
    void saveResourceSpeciesSnapshot(std::ofstream &file, const ResourceSpecies* const &species) const override;

    /// Save water (moisture) snapshot to file.
    void saveWaterSnapshot(std::ofstream &file) const override;

    /**
     * @brief Serialization method for persistence.
     *
     * @tparam Archive Archive type.
     * @param ar Archive object.
     * @param version Version number of the class.
     */
    template <class Archive>
    void serialize(Archive &ar, const unsigned int version);
};

BOOST_CLASS_EXPORT_KEY(BranchTerrainCell)


/**
 * @brief Updates all children of a branch concurrently with `tbb::parallel_invoke`.
 * @ingroup weaver_parallelization
 *
 * The index pack expands at compile time into one task per child and returns
 * after all of them finish.
 *
 * @tparam Is Child indices, one for each child of the tree.
 * @param node Branch whose children are updated.
 * @param numberOfTimeSteps Number of time steps to advance.
 * @param maxParallelDepth Depth limit forwarded to the children's update.
 */
template <size_t... Is>
void invoke_children_parallel(BranchTerrainCell* node, const TimeStep& numberOfTimeSteps, unsigned int maxParallelDepth, std::index_sequence<Is...>) {
    tbb::parallel_invoke(
        [node, &numberOfTimeSteps, maxParallelDepth]() {
            // Cada 'Is' se expande en 0, 1, 2, 3... en tiempo de compilación
            node->getMutableChildTerrainCell(Is)->update(numberOfTimeSteps, maxParallelDepth);
        }...
    );
}



#endif /* BRANCH_TERRAINCELL_H_ */
