#ifndef STABLE_UNORDERED_MAP_H_
#define STABLE_UNORDERED_MAP_H_

#include <functional>
#include <cstddef>
#include <map>
#include <memory>
#include <unordered_map>

#include <boost/serialization/archive_input_unordered_map.hpp>
#include <boost/serialization/split_member.hpp>
#include <boost/serialization/unordered_collections_load_imp.hpp>
#include <boost/serialization/unordered_collections_save_imp.hpp>

namespace stable_unordered_map_detail {

template <typename OrderedMap>
class OrderedCollectionView
{
public:
	using value_type = typename OrderedMap::value_type;
	using const_iterator = typename OrderedMap::const_iterator;

	explicit OrderedCollectionView(const OrderedMap& entries)
		: entries(entries)
	{
	}

	std::size_t size() const
	{
		return entries.size();
	}

	std::size_t bucket_count() const
	{
		return entries.size();
	}

	const_iterator begin() const
	{
		return entries.begin();
	}

	const_iterator end() const
	{
		return entries.end();
	}

private:
	const OrderedMap& entries;
};

}

// Retains hash-table lookup performance while producing deterministic archives.
template <
	typename Key,
	typename Value,
	typename Hash = std::hash<Key>,
	typename KeyEqual = std::equal_to<Key>,
	typename Allocator = std::allocator<std::pair<const Key, Value>>,
	typename Compare = std::less<Key>>
class StableUnorderedMap : public std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>
{
	using Base = std::unordered_map<Key, Value, Hash, KeyEqual, Allocator>;

public:
	using Base::Base;

	template <typename Archive>
	void save(Archive& archive, const unsigned int) const
	{
		using OrderedMap = std::map<Key, Value, Compare>;

		// A sorted snapshot avoids depending on the runtime hash-table layout.
		const OrderedMap orderedEntries(this->begin(), this->end());
		const stable_unordered_map_detail::OrderedCollectionView<OrderedMap> view(orderedEntries);
		boost::serialization::stl::save_unordered_collection(archive, view);
	}

	template <typename Archive>
	void load(Archive& archive, const unsigned int)
	{
		using InputFunction = boost::serialization::stl::archive_input_unordered_map<Archive, Base>;
		boost::serialization::stl::load_unordered_collection<Archive, Base, InputFunction>(
			archive, static_cast<Base&>(*this));
	}

	template <typename Archive>
	void serialize(Archive& archive, const unsigned int version)
	{
		boost::serialization::split_member(archive, *this, version);
	}
};

#endif