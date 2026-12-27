#pragma once
#ifndef FOLLOWERS_HUD_H
#define FOLLOWERS_HUD_H

#include <string>
#include <vector>
#include "json_config.h"
#include "fixed_string.h"
#include "common_limits.h"
#include "optional.h"
#include "template_property_types.h"

struct FollowerHudSpec
{
	std::string name;
	fixed_string<MAX_SPRITE_NAME_LENGTH> spriteFull;
	fixed_string<MAX_SPRITE_NAME_LENGTH> spriteEmpty;
	optional<int> packedColor;
};

class FollowerHud : public JSONConfig
{
protected:
	const char* Schema() const override;
	bool ReadFromDocument(const rapidjson::Document& document, const char* fileName) override;
public:
	const FollowerHudSpec* GetFollowerSpec(const char* name);
	const FollowerHudSpec* GetDefaultFollowerSpec() { return &_default; }
private:
	FollowerHudSpec _default;
	std::vector<FollowerHudSpec> _followerSpecs;
};

#endif
