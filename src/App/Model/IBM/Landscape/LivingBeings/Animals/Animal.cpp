#include "App/Model/IBM/Landscape/LivingBeings/Animals/Animal.h"
#include "Misc/SerializationTrace.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"

#include "App/Model/IBM/Landscape/LivingBeings/Animals/Feeding/PredationContext.h"



using namespace std;


Animal::Animal()
	: Edible()
{

}

Animal::Animal(id_type id, AnimalSpecies* const mySpecies, TerrainCell* terrainCell, const Genome* const genome,
		const LifeStage& lifeStage)
	: Edible(id, mySpecies, terrainCell), 
	  genetics(
		&getMutableSpecies()->getMutableGenetics(), genome, getCellEnvironment().getTemperature(),
		getSpecies()->getGrowthBuildingBlock().getCoefficientForMassAforMature(), 
		getSpecies()->getGrowthBuildingBlock().getScaleForMassBforMature(),
		getSpecies()->getTempFromLab()
	  ), 
	  lifeStage(lifeStage), gender(getSpecies()->getRandomGender())
{
	animalSpeciesId = getSpecies()->getAnimalSpeciesId();
}

Animal::Animal(id_type id, AnimalSpecies* const mySpecies, TerrainCell* terrainCell,
		const LifeStage& lifeStage, Gamete* const firstParentGamete, Gamete* const secondParentGamete, 
		const Gender& gender)
	: Edible(id, mySpecies, terrainCell), 
	  genetics(
		&getMutableSpecies()->getMutableGenetics(), firstParentGamete, secondParentGamete,
		getCellEnvironment().getTemperature(),
		getSpecies()->getGrowthBuildingBlock().getCoefficientForMassAforMature(), 
		getSpecies()->getGrowthBuildingBlock().getScaleForMassBforMature(),
		getSpecies()->getTempFromLab()
	  ), 
	  lifeStage(lifeStage), gender(gender)
{
	animalSpeciesId = getSpecies()->getAnimalSpeciesId();
}

Animal::~Animal()
{

}

DryMass Animal::calculateAvailableDryMass(bool, const PointContinuous&, const PreciseDouble&) const
{
	return getGrowthBuildingBlock().getCurrentTotalDryMass();
}

void Animal::onPredated(const DryMass&, bool, const PointContinuous&, const PreciseDouble&, const PredationContext& context)
{
	setNewLifeStage(context.landscape, LifeStage::PREDATED, context.timeStep, context.predatorId, context.timeStepsPerDay);
}

void Animal::updateSignature()
{
	signature = AnimalSignature(getLifeStage(), getAnimalSpeciesId(), getInstar(), getGender());
}

const AnimalSpecies* Animal::getSpecies() const 
{ 
	return static_cast<const AnimalSpecies*>(Edible::getSpecies()); 
}

AnimalSpecies* Animal::getMutableSpecies() 
{ 
	return static_cast<AnimalSpecies*>(Edible::getMutableSpecies()); 
}

const PointContinuous& Animal::getPosition() const
{
	return position;
}

PointContinuous& Animal::getMutablePosition()
{
	return position;
}

const Genetics& Animal::getGenetics() const
{
	return genetics;
}

Genetics& Animal::getMutableGenetics()
{
	return genetics;
}

void Animal::setPosition(const PointContinuous &newPosition)
{
	position = newPosition;
}

void Animal::setPosition(const vector<PreciseDouble> &newPosition)
{
	for(unsigned char i = 0; i < DIMENSIONS; i++)
	{
		setPositionAxisValue(position, i, newPosition[i]);
	}
}

PreciseDouble Animal::applyAllometricModel(const PreciseDouble& coefficient, const PreciseDouble& scale) const
{
	return coefficient * pow(getGrowthBuildingBlock().getCurrentTotalDryMass().getValue(), scale);
}

#ifdef DEBUG
	void Animal::deserializeDebugVariables()
	{
		getMutableGenetics().deserializeDebugVariables();

		getMutableGrowthBuildingBlock().deserializeDebugVariables();
	}
#endif


void Animal::setSpecies(Species* newSpecies)
{
	Edible::setSpecies(newSpecies);

	genetics.setAnimalSpeciesGenetics(&getMutableSpecies()->getMutableGenetics());
}


BOOST_SERIALIZATION_ASSUME_ABSTRACT(Animal)

template <class Archive>
void Animal::serialize(Archive &ar, const unsigned int) 
{
	WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<Edible>(*this));

	WEAVER_SERIALIZE_FIELD(ar, genetics);

	WEAVER_SERIALIZE_FIELD(ar, lifeStage);

    WEAVER_SERIALIZE_FIELD(ar, gender);

    WEAVER_SERIALIZE_FIELD(ar, position);

	WEAVER_SERIALIZE_FIELD(ar, animalSpeciesId);

	WEAVER_SERIALIZE_FIELD(ar, signature);
}

// // Specialisation
template void Animal::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void Animal::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void Animal::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void Animal::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
