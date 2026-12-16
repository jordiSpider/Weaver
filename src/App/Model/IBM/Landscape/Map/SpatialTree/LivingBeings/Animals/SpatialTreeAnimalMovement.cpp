#include "App/Model/IBM/Landscape/Map/SpatialTree/LivingBeings/Animals/SpatialTreeAnimal.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include "App/Model/IBM/Landscape/Map/MapWorld.h"
#include "App/Model/IBM/Landscape/Map/Geometry/Geometry.h"
#include "App/Model/IBM/Landscape/Map/Navigation/AnimalNavigation.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RouteFollowingPolicy.h"
#include "App/Model/IBM/Landscape/Map/Navigation/RoutePlanner.h"
#include "App/Model/IBM/Landscape/Map/Map.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/CellValue.h"
#include "App/Model/IBM/Landscape/Map/TerrainCells/TerrainCell.h"
#include "App/Model/IBM/Maths/Random.h"

#include <unordered_set>
#include <utility>

using namespace std;

void SpatialTreeAnimal::setRouteDestinationSelectionPolicy(shared_ptr<const RouteDestinationSelectionPolicy> policy)
{
    navigation->setRouteDestinationSelectionPolicy(std::move(policy));
}

void SpatialTreeAnimal::setDestinationSelectionPolicy(shared_ptr<const DestinationSelectionPolicy> policy)
{
    navigation->setDestinationSelectionPolicy(std::move(policy));
}

void SpatialTreeAnimal::setRouteCostPolicy(shared_ptr<const RouteCostPolicy> policy)
{
    navigation->setRouteCostPolicy(std::move(policy));
}

void SpatialTreeAnimal::setRoutePlanner(shared_ptr<const RoutePlanner> planner)
{
    navigation->setRoutePlanner(std::move(planner));
}

void SpatialTreeAnimal::setRouteFollowingPolicy(shared_ptr<const RouteFollowingPolicy> policy)
{
    navigation->setRouteFollowingPolicy(std::move(policy));
}

bool SpatialTreeAnimal::searchTargetToTravelTo(AnimalWorld* const landscape, const PreciseDouble &scopeArea, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchEdibilityValueGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchPredationRiskGlobal, CustomIndexedVector<Instar, PreciseDouble>& maximumPatchConspecificBiomassGlobal)
{
    bool withoutDestinations = false;
    PointContinuous lastDestination = getPosition();


    decisions.setNewDestination();

    bool searchNeighborsWithFemales = (getGender() == Gender::MALE && getGrowthBuildingBlock().isMature());

    bool searchNeighborsWithMales = (getGender() == Gender::FEMALE && getGrowthBuildingBlock().isMature() && !isMated());

    vector<CellValue> bestEvaluations;

    if (scopeArea > 0.0) {
        getMutableTerrainCell()->getNeighboursAtSameResolution(bestEvaluations, getPosition(), scopeArea, searchNeighborsWithFemales, searchNeighborsWithMales, this, maximumPatchEdibilityValueGlobal, maximumPatchPredationRiskGlobal, maximumPatchConspecificBiomassGlobal);

        if (bestEvaluations.empty())
        {
            throwLineInfoException("bestEvaluations is empty");
        }
    }

    if(bestEvaluations.empty())
    {
        navigation->clearRoute();
        setAtDestination(true);
        return true;
    }


    for (auto& elem : bestEvaluations) {
        elem.calculateValuePerceived(*this);
    }


    const vector<size_t> candidateOrder = navigation->rankCandidates(bestEvaluations.size(),
        [&bestEvaluations](const size_t left, const size_t right) { return bestEvaluations[left] > bestEvaluations[right]; });
    Map* const map = landscape->getMutableMap();
    TerrainCell* const startCell = getMutableTerrainCell();
    const PreciseDouble animalBodySection = getSpecies()->getPoreUsePerInstar(getInstar());
    vector<RouteGoal> routeGoals;
    unordered_set<const TerrainCell*> goalCells;
    constexpr size_t maxDestinationSamples = 8u;
    constexpr size_t maxPolygonSamplingAttempts = 16u;

    for (const size_t candidateIndex : candidateOrder)
    {
        if (candidateIndex >= bestEvaluations.size())
        {
            continue;
        }

        const CellValue& candidate = bestEvaluations[candidateIndex];
        RingModel targetArea;
        if (candidate.fullCoverage)
        {
            targetArea = *candidate.cellEffectiveArea;
        }
        else
        {
            targetArea = Geometry::calculateIntersection(
                Geometry::makeSphere(getPosition(), scopeArea),
                *candidate.cellEffectiveArea);
        }

        if (targetArea.empty())
        {
            continue;
        }
        const BoxModel targetAreaBounds = boost::geometry::return_envelope<BoxModel>(targetArea);

        bool foundGoalForCell = false;
        for (size_t sampleIndex = 0u; sampleIndex < maxDestinationSamples && !foundGoalForCell; ++sampleIndex)
        {
            PointContinuous targetPoint;
            if (candidate.fullCoverage)
            {
                targetPoint = Geometry::generateRandomPointOnBox(targetArea);
            }
            else
            {
                bool foundPointInArea = false;
                for (size_t attempt = 0u; attempt < maxPolygonSamplingAttempts; ++attempt)
                {
                    targetPoint = PointContinuous(
                        Random::randomUniform(boost::geometry::get<0>(targetAreaBounds.min_corner()), boost::geometry::get<0>(targetAreaBounds.max_corner())).getValue(),
                        Random::randomUniform(boost::geometry::get<1>(targetAreaBounds.min_corner()), boost::geometry::get<1>(targetAreaBounds.max_corner())).getValue());
                    if (Geometry::withinPolygon(targetPoint, targetArea))
                    {
                        foundPointInArea = true;
                        break;
                    }
                }
                if (!foundPointInArea)
                {
                    break;
                }
            }

            if (!map->isTraversable(targetPoint, animalBodySection))
            {
                continue;
            }

            const TerrainCell* const goalCell = map->getCell(targetPoint);
            if (goalCell == nullptr)
            {
                continue;
            }
            if (goalCells.contains(goalCell))
            {
                foundGoalForCell = true;
                break;
            }

            routeGoals.push_back({goalCell, targetPoint, routeGoals.size()});
            goalCells.insert(goalCell);
            foundGoalForCell = true;
        }
    }

    const size_t goalIndex = navigation->planRouteToBestGoal(
        *map, *startCell, getPosition(), routeGoals, *this, animalBodySection);
    if (goalIndex >= routeGoals.size())
    {
        setAtDestination(true);
        return true;
    }

    const RouteGoal& selectedGoal = routeGoals[goalIndex];
    setTargetNeighborToTravelTo(make_pair(PointMap(selectedGoal.cell->getPosition()), selectedGoal.position));
    setAtDestination(false);


    if(isSated() && getGrowthBuildingBlock().isMature() && getGender() == Gender::MALE)
    {
        bool samePoint = true;

        for(unsigned char axis = 0; axis < DIMENSIONS; axis++)
        {
            samePoint = samePoint && (getPositionAxisValue(lastDestination, axis) == getPositionAxisValue(getTargetNeighborToTravelTo().second, axis));
        }

        if(samePoint)
        {
            withoutDestinations = true;
            navigation->clearRoute();
            setAtDestination(true);
        }
    }


    return withoutDestinations;
}

void SpatialTreeAnimal::move(AnimalWorld* const landscape, const TimeStep numberOfTimeSteps, const PreciseDouble& timeStepsPerDay, 
        const bool saveMovements, fmt::memory_buffer& movementsText, const bool saveActivity, 
        fmt::memory_buffer& activitiesText)
{
    removeCurrentPrey();

    if(saveMovements)
    {
        fmt::format_to(fmt::appender(movementsText), "{}\t{}\t{}\t{}",
            numberOfTimeSteps.getValue(), getId(), 
            getPositionAxisValue(getPosition(), 0).getValue(), getPositionAxisValue(getPosition(), 1).getValue()
        );
    }

    Day initialDay = Day(numberOfTimeSteps, timeStepsPerDay) + Day((distanceTravelled / getSearchAreaRadius()) * timeStepsPerDay);

    // Increase the number of movement attempts
	stepsAttempted++;

	Map* const map = landscape->getMutableMap();
	const PreciseDouble sectionSize = getSpecies()->getPoreUsePerInstar(getInstar());
    const PreciseDouble remainingMovement = getSearchAreaRadius() - distanceTravelled;
    RouteFollowingResult movement = navigation->advance(
        *map, *getMutableTerrainCell(), getPosition(), getTargetNeighborToTravelTo().second,
        *this, remainingMovement, sectionSize);

    setAtDestination(movement.atDestination);

    PreciseDouble distanceToAdd = Geometry::calculateDistanceBetweenPoints(getPosition(), movement.position);

    increaseDistanceTravelled(distanceToAdd);

    if(getMutableTerrainCell() != movement.terrainCell)
    {
        getMutableTerrainCell()->migrateAnimalTo(landscape, this, static_cast<TerrainCell*>(movement.terrainCell), movement.position);
    }
    else
    {
        setPosition(movement.position);
    }

    if(saveMovements)
    {
        fmt::format_to(fmt::appender(movementsText), "\t{}\t{}\t{}\t{}\t{}\n",
            getPositionAxisValue(getPosition(), 0).getValue(), getPositionAxisValue(getPosition(), 1).getValue(),
			getDistanceTravelled(), getSearchAreaRadius(), isExhausted()
        );
    }

    Day finalDay = Day(numberOfTimeSteps, timeStepsPerDay) + Day((distanceTravelled / getSearchAreaRadius()) * timeStepsPerDay);

    if(saveActivity)
    {
        fmt::format_to(fmt::appender(activitiesText), "{}\t{}\t{}\t{}\t{}\t{}\n",
            getId(), getSpecies()->getScientificName(), EnumClass<ActivityType>::to_string(ActivityType::MOVING),
            initialDay.getValue().getValue(), finalDay.getValue().getValue(), (finalDay - initialDay).getValue().getValue()
        );
    }


    if(isAtDestination() && getLifeStage() == LifeStage::REPRODUCING)
    {
        setInBreedingZone(true);
    }


    // if(getLifeStage() != LifeStage::PREDATED)
    // {
    //     if(checkStepCellLeaving())
    //     {
    //         searchTargetToTravelTo(getScopeAreaRadius(), withoutDestinations);

    //         if(!withoutDestinations)
    //         {
    //             moveOneStep(landscape, saveActivity, activityContent, saveMovements, movementsContent, actualTimeStep, timeStepsPerDay, edibilitiesContent, saveAnimalsEachDayPredationProbabilities, predationProbabilitiesContent, competitionAmongResourceSpecies, withoutDestinations);
    //         }
    //     }
    // } 
}



