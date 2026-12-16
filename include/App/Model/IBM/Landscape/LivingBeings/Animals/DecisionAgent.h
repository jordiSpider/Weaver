#ifndef DECISION_AGENT_H_
#define DECISION_AGENT_H_

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Animal.h"
#include "App/Model/IBM/Landscape/LivingBeings/Core/Instar.h"
#include "Misc/Units/StructuralUnits.h"
#include "Misc/Maths/PreciseDouble.h"


/**
 * @brief What the decision models (predation, edibility, escape, cell quality) need from an animal.
 *
 * Lets the decision code depend on this contract instead of on AnimalNonStatistical.
 */
class DecisionAgent : public Animal {
public:
	using Animal::Animal;

	DecisionAgent() = default;

	virtual ~DecisionAgent() = default;

	virtual DryMass calculateMassLoad() const = 0;

	virtual const PreciseDouble& getPreference(const Species::ID& preySpeciesId, const Instar& preyInstar) const = 0;

	virtual DryMass calculateAssimilatedMass(const DryMass& nonAssimilatedMass, const Species::ID& preySpeciesId, const Instar& preyInstar) const = 0;

	virtual const PreciseDouble& getVoracity() const = 0;

	virtual const PreciseDouble& getSpeed() const = 0;

	virtual const PreciseDouble& getScopeAreaRadius() const = 0;

	virtual const PreciseDouble& getInteractionAreaRadius() const = 0;
};

#endif /* DECISION_AGENT_H_ */
