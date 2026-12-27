#pragma once
#ifndef INVENTORY_HUD_H
#define INVENTORY_HUD_H

#include <string>
#include <vector>
#include "json_config.h"
#include "fixed_string.h"
#include "common_limits.h"

#define INVENTORY_PLACE_HIDE -1
#define INVENTORY_PLACE_DEFAULT 0
#define INVENTORY_PLACE_TOP_LEFT 1
#define INVENTORY_PLACE_TOP_RIGHT 2
#define INVENTORY_PLACE_BOTTOM_CENTER 3

struct InventoryItemHudSpec
{
	std::string itemName;
	fixed_string<MAX_SPRITE_NAME_LENGTH> spriteName;
	int packedColor{0};
	int alpha{0};
	int position{INVENTORY_PLACE_DEFAULT};
	bool showInHistory{true};
	bool showInJournal{true};
	bool showCountWhenOne{false};
};

class InventoryHudSpec : public JSONConfig
{
protected:
	const char* Schema() const override;
	bool ReadFromDocument(const rapidjson::Document& document, const char* fileName) override;
public:
	const InventoryItemHudSpec* GetInventoryItemSpec(const char* itemName);

	int DefaultSpriteAlpha() const { return defaultSpriteAlpha; }
	int TextAlpha() const { return textAlpha; }

	const InventoryItemHudSpec& GetAntidoteSpec() const {
		return antidote;
	}
	const InventoryItemHudSpec& GetRadcanSpec() const {
		return radiation;
	}
	const InventoryItemHudSpec& GetAdrenalineSpec() const {
		return adrenaline;
	}
private:
	std::vector<InventoryItemHudSpec> inventory;
	InventoryItemHudSpec antidote;
	InventoryItemHudSpec radiation;
	InventoryItemHudSpec adrenaline;
	int defaultSpriteAlpha{175};
	int textAlpha{225};
};

#endif
