#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include "followers.h"
#include "followers_hud.h"
#include "color_utils.h"

const char followers[] = R"(
{
	"fast_recruit_monsters": ["monster_scientist", "monster_barney"],
	"fast_recruit_range": 666
}
)";

TEST(Followers, Parse) {
	FollowersDescription f;
	ASSERT_TRUE(f.ReadFromContents(followers, ""));

	EXPECT_EQ(f.FastRecruitRange(), 666);

	std::array<std::string, 2> a = {"monster_scientist", "monster_barney"};
	EXPECT_TRUE(std::equal(f.RecruitsBegin(), f.RecruitsEnd(), a.cbegin()));
}

const char followersNonunique[] = R"(
{
	"fast_recruit_monsters": ["monster_barney", "monster_scientist", "monster_barney"],
}
)";

TEST(Followers, NonUniqueFollowers) {
	FollowersDescription f;
	ASSERT_FALSE(f.ReadFromContents(followersNonunique, ""));
}

const char followerHud[] = R"(
{
	"followers": {
		"monster_barney": {
			"sprite_full": "barney_full",
			"sprite_empty": "barney_empty",
			"color": [0, 0, 255]
		},
		"monster_scientist": {
			"sprite_full": "sci_full",
			"sprite_empty": "sci_empty",
			"color": [200, 200, 200]
		},
		"grunt": {
			"color": [0, 220, 0]
		},
		"vort": {
			"sprite_full": "vort_full",
			"sprite_empty": "vort_empty",
		}
	},
	"default": {
		"sprite_full": "person_full",
		"sprite_empty": "person_empty"
	}
}
)";

TEST(Followers, HUD) {
	FollowerHud f;
	ASSERT_TRUE(f.ReadFromContents(followerHud, ""));

	const FollowerHudSpec* defaultSpec = f.GetDefaultFollowerSpec();
	EXPECT_STREQ(defaultSpec->spriteFull.c_str(), "person_full");
	EXPECT_STREQ(defaultSpec->spriteEmpty.c_str(), "person_empty");

	const FollowerHudSpec* barneySpec = f.GetFollowerSpec("monster_barney");
	ASSERT_TRUE(barneySpec != nullptr);

	EXPECT_STREQ(barneySpec->spriteFull.c_str(), "barney_full");
	EXPECT_STREQ(barneySpec->spriteEmpty.c_str(), "barney_empty");
	ASSERT_TRUE(barneySpec->packedColor.has_value());
	EXPECT_EQ(*barneySpec->packedColor, PackRGB(0, 0, 255));

	const FollowerHudSpec* sciSpec = f.GetFollowerSpec("monster_scientist");
	ASSERT_TRUE(sciSpec != nullptr);

	EXPECT_STREQ(sciSpec->spriteFull.c_str(), "sci_full");
	EXPECT_STREQ(sciSpec->spriteEmpty.c_str(), "sci_empty");
	ASSERT_TRUE(sciSpec->packedColor.has_value());
	EXPECT_EQ(*sciSpec->packedColor, PackRGB(200, 200, 200));

	const FollowerHudSpec* gruntSpec = f.GetFollowerSpec("grunt");
	ASSERT_TRUE(gruntSpec != nullptr);

	EXPECT_TRUE(gruntSpec->spriteFull.empty());
	EXPECT_TRUE(gruntSpec->spriteEmpty.empty());
	EXPECT_TRUE(gruntSpec->packedColor.has_value());
	EXPECT_EQ(*gruntSpec->packedColor, PackRGB(0, 220, 0));

	const FollowerHudSpec* vortSpec = f.GetFollowerSpec("vort");
	ASSERT_TRUE(vortSpec != nullptr);
	EXPECT_STREQ(vortSpec->spriteFull.c_str(), "vort_full");
	EXPECT_STREQ(vortSpec->spriteEmpty.c_str(), "vort_empty");
	EXPECT_FALSE(vortSpec->packedColor.has_value());
}

const char followerHudNoEmpty[] = R"(
{
	"followers": {
		"person": {
			"sprite_full": "person_full"
		}
	}
}
)";

const char followerHudNoFull[] = R"(
{
	"followers": {
		"person": {
			"sprite_empty": "person_empty"
		}
	}
}
)";

TEST(Followers, BothFullAndEmptyMustBeDefined) {
	FollowersDescription f;
	ASSERT_FALSE(f.ReadFromContents(followerHudNoEmpty, ""));
	ASSERT_FALSE(f.ReadFromContents(followerHudNoFull, ""));
}
