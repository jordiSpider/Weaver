#ifndef EDIBLE_ID_GENERATOR_H_
#define EDIBLE_ID_GENERATOR_H_

#include "Misc/Types.h"


/// Source of unique identifiers for edible entities.
class EdibleIdGenerator {
public:
	virtual ~EdibleIdGenerator() = default;

	virtual id_type generateEdibleId() = 0;
};

#endif /* EDIBLE_ID_GENERATOR_H_ */
