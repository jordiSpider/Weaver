#ifndef ANIMAL_FEEDING_H_
#define ANIMAL_FEEDING_H_

#include <tuple>
#include <vector>

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Prey.h"
#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

class Edible;
struct PredationContext;

class AnimalFeeding
{
public:
	using Candidate = std::tuple<Edible*, DryMass, bool>;
	using Candidates = std::vector<Candidate>;

	Prey& getCurrentPrey();
	const Prey& getCurrentPrey() const;
	void setCurrentPrey(const Prey& prey);
	void clearCurrentPrey();
	Candidates& getCandidates();
	const Candidates& getCandidates() const;

	DryMass capture(const Candidates& candidates, const PreciseDouble& remainingVoracity,
		const PointContinuous& position, const PreciseDouble& radius, const PredationContext& context) const;

private:
	Prey currentPrey;
	Candidates candidates;
};

#endif
