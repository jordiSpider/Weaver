#ifndef CELL_ENVIRONMENT_H_
#define CELL_ENVIRONMENT_H_

#include "App/Model/IBM/Physics/Temperature.h"
#include "App/Model/IBM/Landscape/Map/Geometry/GeometryTypes.h"
#include "Misc/Maths/PreciseDouble.h"


/**
 * @brief Minimal view of the cell where a living being is located.
 *
 * Lets living beings read the environmental conditions of their cell
 * without depending on the concrete terrain cell implementation.
 */
class CellEnvironment {
public:
	virtual ~CellEnvironment() = default;

	virtual const Temperature& getTemperature() const = 0;

	virtual const PreciseDouble& getMoisture() const = 0;

	virtual const RingModel& getEffectiveArea() const = 0;
};

#endif /* CELL_ENVIRONMENT_H_ */
