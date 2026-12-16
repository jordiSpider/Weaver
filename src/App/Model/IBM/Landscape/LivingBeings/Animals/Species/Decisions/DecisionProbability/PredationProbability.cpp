
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/Decisions/DecisionProbability/PredationProbability.h"
#include "Misc/SerializationTrace.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Species/AnimalSpecies.h"


#include "App/Model/IBM/Landscape/LivingBeings/Animals/DecisionAgent.h"
#include "App/Model/IBM/Landscape/LivingBeings/Animals/Decisions/AnimalPredationDensity.h"


using namespace std;
using json = nlohmann::json;


PredationProbability::PredationProbability()
    : EdibleDecisionProbability()
{

}

PredationProbability::PredationProbability(const json& config, const AnimalSpeciesGenetics& genetics, const unsigned int numberOfInstars, const PreciseDouble& pdfThreshold, const SensoryModel* const sensoryModel)
    : EdibleDecisionProbability(config, genetics.getPredationProbabilityWeightTraits()), 
      escapeProbability(config["escapeProbability"], genetics, sensoryModel), maximumPDF(numberOfInstars, 0.0),
      pdfThreshold(pdfThreshold), useGlobalMaximumPreyVoracity(config["useGlobalMaximumPreyVoracity"].get<bool>())
{
    initProbabilityFunctions();
}

PredationProbability::~PredationProbability()
{
    
}


void PredationProbability::deserializeProbabilityFunctions()
{
    DecisionProbability::deserializeProbabilityFunctions();

    escapeProbability.deserializeProbabilityFunctions();
}

void PredationProbability::setSensoryModel(const SensoryModel* sensoryModel)
{
    escapeProbability.setSensoryModel(sensoryModel);
}


void PredationProbability::initProbabilityFunctions()
{
    setProbabilityFunction(
        static_cast<size_t>(PredationProbabilityWeightType::Preach),
        [this](const DecisionAgent& predator, const Edible& prey, const DryMass& preyDryMass) { 
            return calculateReachProbability(predator, static_cast<const DecisionAgent&>(prey), preyDryMass); 
        }
    );

    setProbabilityFunction(
        static_cast<size_t>(PredationProbabilityWeightType::Ppdf),
        [this](const DecisionAgent& predator, const Edible& prey, const DryMass& preyDryMass) { 
            return calculateInterpolatedProbabilityDensityFunction(predator, static_cast<const DecisionAgent&>(prey), preyDryMass); 
        }
    );

    setProbabilityFunction(
        static_cast<size_t>(PredationProbabilityWeightType::PvorPred),
        [this](const DecisionAgent& predator, const Edible& prey, const DryMass& preyDryMass) { 
            return calculateVoracityPredatorProbability(predator, static_cast<const DecisionAgent&>(prey), preyDryMass); 
        }
    );

    setRemainingProbabilityFunction(
        [this](const DecisionAgent& predator, const Edible& prey, const DryMass& preyDryMass) { 
            return calculateVoracityPreyProbability(predator, static_cast<const DecisionAgent&>(prey), preyDryMass); 
        }
    );
}


const std::vector<IndividualTrait>& PredationProbability::getWeightIndividualTraits(const DecisionAgent& predator) const
{
    return predator.getGenetics().getPredationProbabilityWeightIndividualTraits();
}


PreciseDouble PredationProbability::calculateValue(const DecisionAgent& predator, const Edible& prey, const DryMass& preyDryMass) const
{
    if(prey.getSpecies()->isMobile())
    {
        try
        {
            return DecisionProbability::calculateValue(predator, prey, preyDryMass);
        }
        catch(const LineInfoException&)
        {
            return 0.0;
        }
    }
    else
    {
        return 1.0;
    }
}


PreciseDouble PredationProbability::calculateReachProbability(const DecisionAgent& predator, const DecisionAgent& prey, const DryMass& preyDryMass)
{
    return 1.0 - escapeProbability.calculateValue(predator, prey, preyDryMass);
}

PreciseDouble PredationProbability::calculateInterpolatedProbabilityDensityFunction(const DecisionAgent& predator, const DecisionAgent& prey, const DryMass&)
{
    PreciseDouble probabilityDensityFunction = AnimalPredationDensity::calculate(predator, prey);

    if(probabilityDensityFunction < getPdfThreshold())
    {
        throwLineInfoException("Below the threshold.");
    }

    updateMaximumPDF(predator.getInstarToEvaluateCells(), probabilityDensityFunction);

    return probabilityDensityFunction / getMaximumPDF(predator.getInstarToEvaluateCells());
}

PreciseDouble PredationProbability::calculateVoracityPredatorProbability(const DecisionAgent& predator, const DecisionAgent&, const DryMass&)
{
	return predator.getVoracity() / predator.getSpecies()->getDecisionsBuildingBlock()->getMaximumVoracity(predator.getGrowthBuildingBlock().getInstar());
}

PreciseDouble PredationProbability::calculateVoracityPreyProbability(const DecisionAgent& predator, const DecisionAgent& prey, const DryMass&)
{
    PreciseDouble maximumVoracity;

    if(useGlobalMaximumPreyVoracity)
    {
        maximumVoracity = predator.getSpecies()->getDecisionsBuildingBlock()->getMaximumPreyVoracity(predator.getGrowthBuildingBlock().getInstar());
    }
    else
    {
        maximumVoracity = prey.getSpecies()->getDecisionsBuildingBlock()->getMaximumVoracity(prey.getGrowthBuildingBlock().getInstar());
    }

    return prey.getVoracity() / maximumVoracity;
}



void PredationProbability::updateMaximumPDF(const Instar& instar, const PreciseDouble& newValue)
{
    maximumPDF[instar] = fmax(maximumPDF[instar], newValue);
}

const PreciseDouble& PredationProbability::getMaximumPDF(const Instar& instar) const
{
    return maximumPDF[instar];
}

const PreciseDouble& PredationProbability::getPdfThreshold() const
{
    return pdfThreshold;
}



BOOST_CLASS_EXPORT(PredationProbability)

template <class Archive>
void PredationProbability::serialize(Archive &ar, const unsigned int) {
    WEAVER_SERIALIZE_FIELD(ar, boost::serialization::base_object<EdibleDecisionProbability>(*this));

    WEAVER_SERIALIZE_FIELD(ar, escapeProbability);
    
    WEAVER_SERIALIZE_FIELD(ar, maximumPDF);

    WEAVER_SERIALIZE_FIELD(ar, pdfThreshold);

    WEAVER_SERIALIZE_FIELD(ar, useGlobalMaximumPreyVoracity);
}

// Specialisation
template void PredationProbability::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void PredationProbability::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void PredationProbability::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void PredationProbability::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
