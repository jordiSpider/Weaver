#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "Misc/JsonValidator/Elements/Object.h"

TEST(NullPropertyTests, RequiresNullablePropertyButDoesNotValidateItsValue)
{
	const nlohmann::json schema = {
		{"properties", {
			{"serializationDebug", {
				{"type", "boolean"},
				{"nullProperty", true}
			}}
		}}
	};
	Object object(schema);

	EXPECT_ANY_THROW(object.validate(nlohmann::json::object()));
	EXPECT_NO_THROW(object.validate({{"serializationDebug", true}}));
	EXPECT_NO_THROW(object.validate({{"serializationDebug", nullptr}}));
	EXPECT_NO_THROW(object.validate({{"serializationDebug", "true"}}));
}

TEST(NullPropertyTests, KeepsPropertiesRequiredByDefault)
{
	const nlohmann::json schema = {
		{"properties", {
			{"enabled", {{"type", "boolean"}}}
		}}
	};
	Object object(schema);

	EXPECT_ANY_THROW(object.validate(nlohmann::json::object()));
	EXPECT_NO_THROW(object.validate({{"enabled", false}}));
}
