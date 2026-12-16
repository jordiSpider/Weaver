#ifndef SERIALIZATION_ROUND_TRIP_H_
#define SERIALIZATION_ROUND_TRIP_H_

#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>
#include <boost/archive/text_oarchive.hpp>

#include <sstream>

namespace serialization_test {

struct TextArchives {
	using Output = boost::archive::text_oarchive;
	using Input = boost::archive::text_iarchive;
};

struct BinaryArchives {
	using Output = boost::archive::binary_oarchive;
	using Input = boost::archive::binary_iarchive;
};

template <typename ArchivePair, typename T>
void roundTrip(const T& source, T& restored)
{
	std::stringstream stream;
	{
		typename ArchivePair::Output archive(stream);
		archive << source;
	}

	stream.seekg(0);
	{
		typename ArchivePair::Input archive(stream);
		archive >> restored;
	}
}

template <typename ArchivePair, typename T>
T roundTrip(const T& source)
{
	T restored{};
	roundTrip<ArchivePair>(source, restored);
	return restored;
}

}

#endif
