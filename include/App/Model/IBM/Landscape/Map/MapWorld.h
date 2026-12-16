#ifndef MAP_WORLD_H_
#define MAP_WORLD_H_

#include "App/Model/IBM/Landscape/LivingBeings/Animals/AnimalWorld.h"


/**
 * @brief Services the map, its terrain cells and patch appliers need from the world.
 *
 * Lets the map layer depend on this contract instead of on the concrete Landscape.
 */
class MapWorld : public AnimalWorld {
public:
	virtual ~MapWorld() = default;

	virtual const Map* getMap() const = 0;

	virtual id_type generateResourceId() = 0;

	virtual bool getCompetitionAmongResourceSpecies() const = 0;
};

#endif /* MAP_WORLD_H_ */
