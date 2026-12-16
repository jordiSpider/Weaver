#include "App/Model/IBM/Landscape/Map/Map.h"

#include "App/Model/IBM/Landscape/Map/SpatialTree.h"

Map* Map::createInstance(const nlohmann::json& mapInfo, MoistureSource* const moistureBaseSource)
{
	switch (EnumClass<Type>::stringToEnumValue(mapInfo["mapType"].get<std::string>()))
	{
		case Type::SpatialTree:
			return new SpatialTree(mapInfo["landscapeWideParams"], mapInfo["spatialTreeParams"], moistureBaseSource);
		default:
			throwLineInfoException("Default case");
	}
}
