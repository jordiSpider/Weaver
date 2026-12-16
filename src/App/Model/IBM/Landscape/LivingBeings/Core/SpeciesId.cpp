#include "App/Model/IBM/Landscape/LivingBeings/Core/SpeciesId.h"
#include "Misc/SerializationTrace.h"

#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>
#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>


using namespace std;


SpeciesId::SpeciesId()
{

}

SpeciesId::SpeciesId(const id_type& value)
	: value(value)
{

}

const id_type& SpeciesId::getValue() const
{
	return value;
}

SpeciesId::operator size_t() const {
	return static_cast<size_t>(value);
}

size_t hash<SpeciesId>::operator()(const SpeciesId& id) const
{
	return hash<size_t>{}(id.getValue());
}

template <class Archive>
void SpeciesId::serialize(Archive &ar, const unsigned int) {
	WEAVER_SERIALIZE_FIELD(ar, value);
}

template void SpeciesId::serialize<boost::archive::text_iarchive>(boost::archive::text_iarchive&, const unsigned int);
template void SpeciesId::serialize<boost::archive::text_oarchive>(boost::archive::text_oarchive&, const unsigned int);

template void SpeciesId::serialize<boost::archive::binary_iarchive>(boost::archive::binary_iarchive&, const unsigned int);
template void SpeciesId::serialize<boost::archive::binary_oarchive>(boost::archive::binary_oarchive&, const unsigned int);
