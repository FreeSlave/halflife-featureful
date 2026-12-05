#include "followers_hud.h"
#include "json_utils.h"
#include "color_utils.h"

#include <algorithm>

using namespace rapidjson;

const char hudFollowersSchema[] = R"(
{
	"type": "object",
	"definitions": {
		"follower": {
			"type": "object",
			"properties": {
				"sprite_full": {
					"type": "string"
				},
				"sprite_empty": {
					"type": "string"
				},
				"color": {
					"$ref": "definitions.json#/color"
				}
			},
			"additionalProperties": false,
			"dependencies": {
				"sprite_full": ["sprite_empty"],
				"sprite_empty": ["sprite_full"]
			}
		}
	},
	"properties": {
		"followers": {
			"type": "object",
			"additionalProperties": {
				"$ref" : "#/definitions/follower"
			}
		},
		"default": {
			"$ref" : "#/definitions/follower"
		}
	},
	"additionalProperties": false,
}
)";

const char* FollowerHud::Schema() const
{
	return hudFollowersSchema;
}

bool FollowerHud::ReadFromDocument(const rapidjson::Document& document, const char* fileName)
{
	auto parseHudSpec = [](FollowerHudSpec& spec, const Value& value)
	{
		UpdatePropertyFromJson(spec.spriteFull, value, "sprite_full");
		UpdatePropertyFromJson(spec.spriteEmpty, value, "sprite_empty");

		Color3 color;
		if (UpdatePropertyFromJson(color, value, "color"))
		{
			spec.packedColor = PackRGB(color.r, color.g, color.b);
		}
	};

	HandleJSONMember(document, "followers", [this, &parseHudSpec](const Value& value) {
		for (auto followerIt = value.MemberBegin(); followerIt != value.MemberEnd(); ++followerIt)
		{
			FollowerHudSpec spec;
			spec.name = followerIt->name.GetString();
			parseHudSpec(spec, followerIt->value);
			_followerSpecs.push_back(spec);
		}

		std::sort(_followerSpecs.begin(), _followerSpecs.end(), [](const FollowerHudSpec& a, const FollowerHudSpec& b) {
			return strcmp(a.name.c_str(), b.name.c_str()) < 0;
		});
	});

	HandleJSONMember(document, "default", [this, &parseHudSpec](const Value& value) {
		parseHudSpec(_default, value);
	});

	return true;
}

struct FollowerSpecCompare
{
	bool operator ()(const FollowerHudSpec& lhs, const char* rhs)
	{
		return strcmp(lhs.name.c_str(), rhs) < 0;
	}
	bool operator ()(const char* lhs, const FollowerHudSpec& rhs)
	{
		return strcmp(lhs, rhs.name.c_str()) < 0;
	}
};

const FollowerHudSpec* FollowerHud::GetFollowerSpec(const char *name)
{
	if (_followerSpecs.empty())
		return nullptr;

	auto result = std::equal_range(_followerSpecs.begin(), _followerSpecs.end(), name, FollowerSpecCompare());
	if (result.first != result.second)
		return &(*result.first);
	return nullptr;
}
