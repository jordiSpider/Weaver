#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/PredationDensity.h"

#include "Misc/Maths/Constants.h"

PreciseDouble PredationDensity::calculate(const PreciseDouble& predatorMass, const PreciseDouble& preyMass,
	const PreciseDouble& mu, const PreciseDouble& sigma)
{
	return exp(-0.5 * pow((log(predatorMass / preyMass) - mu) / sigma, 2)) / (sigma * sqrt(2 * PI));
}
