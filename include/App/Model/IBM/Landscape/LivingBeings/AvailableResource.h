#ifndef AVAILABLE_RESOURCE_H_
#define AVAILABLE_RESOURCE_H_

#include <cstddef>

#include "App/Model/IBM/Landscape/LivingBeings/Edible.h"
#include <cstddef>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/Maths/PreciseDouble.h"


/**
 * @brief Resource as seen by an animal that searches for food.
 *
 * Exposes only what a consumer needs, so animals do not depend on the concrete cell resource.
 */
class AvailableResource : public Edible
{
public:
	using Edible::Edible;

	virtual ~AvailableResource() = default;

	virtual size_t getResourceSpeciesIndex() const=0;

	virtual DryMass calculateDryMassAvailable(const bool fullCoverage, const PointContinuous* const sourcePosition, const PreciseDouble &radius) const=0;
};

#endif /* AVAILABLE_RESOURCE_H_ */
