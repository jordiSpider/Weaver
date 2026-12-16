#ifndef SPECIES_ID_H_
#define SPECIES_ID_H_

#include <cstddef>
#include <functional>

#include "Misc/Types.h"

/**
 * @class SpeciesId
 * @brief Type-safe unique identifier of a species, independent from the Species hierarchy.
 */
class SpeciesId
{
public:
	/// Default constructor, creates an empty ID.
	SpeciesId();

	/// Constructs an ID with a specific value.
	SpeciesId(const id_type& value);

	/// Returns the underlying ID value.
	const id_type& getValue() const;

	/// Converts the ID to a size_t for hashing or indexing.
	operator size_t() const;

	template <class Archive>
	void serialize(Archive &ar, const unsigned int version);

private:
	id_type value;
};

template <>
struct std::hash<SpeciesId> {
	std::size_t operator()(const SpeciesId& id) const;
};

#endif /* SPECIES_ID_H_ */
