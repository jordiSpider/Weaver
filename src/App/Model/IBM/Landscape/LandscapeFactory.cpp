#include "App/Model/IBM/Landscape/Landscape.h"

#include "App/Model/IBM/Landscape/AquaticLandscape.h"
#include "App/Model/IBM/Landscape/ArthropodsLandscape.h"
#include "App/Model/IBM/Landscape/DinosaursLandscape.h"
#include "Misc/EnumClass.h"
#include "Exceptions/LineInfoException.h"

Landscape* Landscape::createInstance(const std::string& simulationType)
{
	switch(EnumClass<Type>::stringToEnumValue(simulationType)) {
		case Type::Arthropods:
			return new ArthropodsLandscape();
		case Type::Dinosaurs:
			return new DinosaursLandscape();
		case Type::Aquatic:
			return new AquaticLandscape();
		default:
			throwLineInfoException("Default case");
	}
}
