#pragma once
#ifndef ENT_TEMPLATES_H
#define ENT_TEMPLATES_H

#include "vector.h"
#include "visuals.h"
#include "soundscripts.h"
#include "json_config.h"
#include "fixed_string.h"
#include "optional.h"
#include "tribool.h"
#include "ent_filter.h"
#include "sentences.h"
#include "skillbasedvalue.h"
#include "npc_behavior.h"

#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct ObjectSize
{
	ObjectSize() = default;
	ObjectSize(const Vector& minVec, const Vector& maxVec): mins(minVec), maxs(maxVec) {}
	Vector mins{0.0f, 0.0f, 0.0f};
	Vector maxs{0.0f, 0.0f, 0.0f};
};

struct SquadCapabilities
{
	tribool canRecruit;
	tribool denyRecruiting;
	tribool allowDifferentClassification;
	tribool requireSameClassname;
	tribool requireSameEntTemplate;
};

enum class FlagSetMatch
{
	INVALID = -1,
	ONE = 0,
	ALL,
	NONE,
	EXACT
};

bool MatchFlagSet(int flagSet, int matchedFlagSet, FlagSetMatch matchType);

enum class ValueComparison
{
	UNKNOWN,
	LESS,
	LESS_OR_EQUAL,
	GREATER,
	GREATER_OR_EQUAL
};

enum class ValueModifier
{
	UNKNOWN,
	SET,
	FACTOR,
	SUBTRACT,
	ADD
};

struct DropItemInfo
{
	std::string classname;
	std::string entTemplate;
	std::string pickupName;
	float chance = 1.0f;
	float weight = 1.0f;
};

struct DropItemInfoHandle
{
	DropItemInfoHandle(const DropItemInfo& item): chance(item.chance), weight(item.weight) {
		classname = item.classname.empty() ? nullptr : item.classname.c_str();
		entTemplate = item.entTemplate.empty() ? nullptr : item.entTemplate.c_str();
		pickupName = item.pickupName.empty() ? nullptr : item.pickupName.c_str();
	}

	const char* classname;
	const char* entTemplate;
	const char* pickupName;
	float chance;
	float weight;
};

struct DropItemSet
{
	std::vector<DropItemInfo> items;
	float maxWeight = 0.0f;
};

struct EquipmentItem
{
	enum
	{
		POS_GUN = 0,
		POS_BODY = 1,
	};

	optional<int> weapons;
	FlagSetMatch weaponsMatch{FlagSetMatch::ONE};
	std::string classname;
	std::string entTemplate;
	int position{POS_GUN};
};

struct SupplyInfo
{
	struct Ammo
	{
		std::string name;
		SkillBasedValue amount;
	};

	SkillBasedValue base;

	SkillBasedValue health;
	SkillBasedValue armor;
	bool allowOverheal{false};
	bool allowMedkitCharge{true};
	bool allowArmorOvercharge{false};
	bool armorRequiresSuit{true};
	bool suitArmorUpdate{true};
	std::vector<Ammo> ammo;
	SkillBasedValue airTime;

	bool IsCustomSupply() const;
};

struct ChildVariant
{
	std::string classname;
	std::map<std::string, std::string> parameters;
	float chance{1.0f};

	static ChildVariant FromJSON(const rapidjson::Value& value);
};

struct ChildrenInfo
{
	std::vector<ChildVariant> variants;
};

struct SkillReplacement
{
	enum : short
	{
		STRING,
		COMMON,
		DIFFICULTIES,
		MULTIPLIER
	};

	std::string replacement;
	FloatRange easy{0.0f};
	FloatRange medium{0.0f};
	FloatRange hard{0.0f};
	short type{STRING};
};

struct EntTemplate
{
public:
	struct PainSoundRule
	{
		optional<FloatRange> delay;
		optional<float> chance;
		optional<float> lowerBound;
		tribool allowWhenDying;
	};

	struct DamageConditions
	{
		optional<int> dmgType;
		FlagSetMatch dmgTypeMatch = FlagSetMatch::ONE;
		float dmg = 0.0f;
		ValueComparison dmgComparison = ValueComparison::UNKNOWN;
		optional<EntityFilter> inflictorFilter;
		optional<EntityFilter> attackerFilter;
		optional<EntityFilter> selfFilter;

		enum AttackAffinity
		{
			ANY_SOURCE = 0,
			ENEMY = (1<<0),
			FRIENDLY = (1<<1),
			SELF = (1<<2),
			NEUTRAL = (1<<3)
		};
		int attackAffinity = ANY_SOURCE;
		optional<int> gibPolicy;

		void UpdateFromJSON(const rapidjson::Value& value);
	};

	struct DamageInfoModifier
	{
		float dmg = 0.0f;
		ValueModifier dmgModifier = ValueModifier::UNKNOWN;
		float dmgMinThreshold = 0.0f;
		bool useHealthAsDmg = false;
		bool skip = false;
		tribool noBlood;
		optional<int> gibPolicy;

		void UpdateFromJSON(const rapidjson::Value& value);
	};

	struct Projectile
	{
		enum Detonation
		{
			DETONATE_DEFAULT,
			DETONATE_TOUCH_ANYTHING,
			DETONATE_TOUCH_DAMAGEABLE,
			DETONATE_TOUCH_AIMABLE,
		};

		DamageInfoPatch directDamageInfo;
		RadiusDamageInfoPatch radiusDamageInfo;
		RadiusDamageInfoPatch auraRadiusDamageInfo;
		optional<int> effects;
		short detonateOnTouch{DETONATE_DEFAULT};

		short tracerColor{-1};
		float tracerScale{1.0f};
	};

	static EntityFilter EntityFilterFromJSON(const rapidjson::Value& value);
	static int HitgroupFromJSON(const rapidjson::Value& value);
	static std::vector<int> HitgroupSetFromJSON(const rapidjson::Value& value);

	struct CheckMeleeAttack
	{
		optional<float> distance;
		optional<float> dot;
	};

	struct PunchAngle
	{
		optional<float> pitch;
		optional<float> yaw;
		optional<float> roll;

		void UpdateVector(Vector& vec) const
		{
			if (pitch) {
				vec.x = *pitch;
			}
			if (yaw) {
				vec.y = *yaw;
			}
			if (roll) {
				vec.z = *roll;
			}
		}
	};

	struct TraceHullAttack
	{
		struct Knock
		{
			optional<float> forward;
			optional<float> right;
			optional<float> up;
			tribool playerOnly;
		};

		optional<float> distance;
		optional<float> height;
		bool heightIsFactor = false;
		PunchAngle punchAngle;
		Knock knock;
		DamageInfoPatch damageInfo;
		tribool spawnBlood;

		std::string hitSoundScript;
		std::string missSoundScript;
		std::string soundScript;
		float soundScriptChance{1.0f};

		optional<int> combatVolume;
	};

	struct LeapAttack
	{
		DamageInfoPatch damageInfo;
		PunchAngle punchAngle;
		tribool spawnBlood;
		float maxJumpSpeed{0.0f};
		float maxJumpHeight{0.0f};
		optional<int> animationEvent;
		optional<float> startFrameFraction;
		tribool setTouchEarly;
		tribool allowHitOnGround;
		optional<int> jumpCombatVolume;
		optional<int> hitCombatVolume;
	};

	struct TraceAttackRule
	{
		struct Conditions : public DamageConditions
		{
			std::vector<int> hitgroups;
			bool invertHitgroupCheck = false;

			void UpdateFromJSON(const rapidjson::Value& value);
		};
		struct Modifier : public DamageInfoModifier
		{
			int hitgroup = -1;

			void UpdateFromJSON(const rapidjson::Value& value);
		};
		struct Effects
		{
			struct Ricochet
			{
				float chance = 0.0f;
				FloatRange scale = 1.0f;
				bool certainOnNewFrame = true;
			};
			struct Tracer
			{
				float chance = 1.0f;
				float variance = 0.3f;
				bool certainOnNewFrame = false;
			};

			optional<Ricochet> ricochet;
			optional<Tracer> tracer;
		};

		Conditions conditions;
		Modifier modifier;
		Effects effects;
		Effects thresholdEffects;

		static TraceAttackRule FromJSON(const rapidjson::Value& value);
	};

	struct TakeDamageRule
	{
		struct Conditions : public DamageConditions {};
		struct Modifier : public DamageInfoModifier {};

		Conditions conditions;
		Modifier modifier;

		static TakeDamageRule FromJSON(const rapidjson::Value& value);
	};

	typedef std::vector<std::pair<int, int>> HitGroupToBlood;

	struct Regeneration
	{
		enum class Resource
		{
			Standard = 0,
			Native,
		};

		float interval{0.5f};
		float healthPerUpdate{0.0f};
		float healthFractionLimit{1.0f};

		bool playSprite{false};

		int particlesPerUpdate{0};
		float particlesFadeTime{0.5f};

		int beamsPerUpdate{0};

		fixed_vector<Resource, 2> regenResourceTypes;
	};

	struct PassiveRegeneration : public Regeneration
	{
		float delayAfterHurt{5.0f};
	};

	struct ActiveRegeneration : public Regeneration
	{
		float healthFractionCombatTrigger{0.6f};
		float healthFractionNonCombatTrigger{1.0f};
		float cooldown{5.0f};
		std::string sequence;
		bool earlyFinish{false};
	};

	struct PowerShieldTakeDamageRule
	{
		DamageConditions conditions;
		float dmgFactor{1.0f};
	};

	struct PowerShieldRecharge
	{
		float delayAfterHurt{3.0f};
		float interval{0.5f};
		float strengthPerUpdate{5.0f};
	};

	struct PowerShield
	{
		SkillBasedValue strength;
		SkillBasedValue absorption{1.0f};

		SkillBasedValue reserve;

		PowerShieldRecharge recharge;

		bool renderShield{true};
		bool renderParticles{false};
		bool renderDebris{true};

		std::vector<PowerShieldTakeDamageRule> takeDamageRules;
	};

	struct Cloaking
	{
		enum
		{
			COND_UNCLOAK = (1<<0),
			COND_MOVING = (1<<1),
			COND_STANDING = (1<<2),
			COND_ATTACKING = (1<<3),
			COND_RELOADING = (1<<4),
			COND_NOT_ON_GROUND = (1<<5),
			COND_ON_GROUND = (1<<6),
			COND_HAS_NO_ENEMY = (1<<7),
			COND_HAS_ENEMY = (1<<8),
			COND_TAKE_DAMAGE = (1<<9),
			COND_HOPPING = (1<<10),
		};

		static constexpr int DefaultConditions = COND_UNCLOAK|COND_MOVING|COND_HAS_NO_ENEMY|COND_HOPPING;
		static constexpr int DefaultCloakSpeed = 50;

		SkillBasedValue ability;
		SkillBasedValue opacity;
		int conditions{DefaultConditions};
		int cloakSpeed{DefaultCloakSpeed};
		optional<int> uncloakSpeed;
	};

	struct Jumping
	{
		static constexpr float DefaultMaxDistance = 360.0f;
		static constexpr float DefaultMaxHeight = 160.0f;

		SkillBasedValue ability;
		float maxDistance{360.0f};
		float maxHeight{160.0f};

		optional<int> animationEvent;
		optional<float> startFrameFraction;

		optional<std::string> startSequence;
		optional<std::string> upSequence;
		optional<std::string> downSequence;
	};

	struct NPCBehavior
	{
		optional<int> chaseEnemyFailed;
		bool playerCanInteract{true};
		tribool investigateSounds;
		tribool coverFromDanger;
		tribool fallOffLedges;
		FOLLOW_FAIL_POLICY followFailPolicy{FOLLOW_FAIL_DEFAULT};
	};

	struct GibInfo
	{
		GibInfo() = default;
		GibInfo(int gibCount, int body): count(gibCount), bodyRange(body) {}

		enum {
			POSITION_BOX,
			POSITION_HEAD
		};

		enum {
			FLY_AWAY_DIRECTED,
			FLY_AWAY_RANDOM
		};

		IntRange count{1};
		IntRange bodyRange{0, -1};
		Visual visual;
		int position{FLY_AWAY_DIRECTED};
		int flyAway{FLY_AWAY_DIRECTED};
		float throwAtPlayerChance{0.0f};
		optional<int> bloodColor;
	};

	typedef std::vector<GibInfo> GibDisposition;

	enum class SoundMaskOp
	{
		Replace,
		Add,
		Remove
	};

	struct WeaponDefinition
	{
		optional<int> weaponBit;
		optional<int> maxClip;
	};

	const char* OwnVisualName() const;
	void SetOwnVisualName(const std::string& name) {
		_ownVisual = name;
	}

	const char* GibVisualName() const;
	void SetGibVisualName(const std::string& name) {
		_gibVisual = name;
	}

	const char* GetSoundScriptNameOverride(const char* name) const;
	void SetSoundScriptReplacement(const char* soundScript, const std::string& replacement);

	const char* GetVisualNameOverride(const char* name) const;
	void SetVisualReplacement(const char* visual, const std::string& replacement);

	const char* GetSoundReplacement(const char* originalSample) const;
	void SetSoundReplacement(const char* originalSample, const char* replacementSample);

	inline std::vector<std::string>::const_iterator PrecachedSoundsBegin() const {
		return _precachedSounds.begin();
	}
	inline std::vector<std::string>::const_iterator PrecachedSoundsEnd() const {
		return _precachedSounds.end();
	}
	void SetPrecachedSounds(std::vector<std::string>&& sounds);

	inline std::vector<std::string>::const_iterator PrecachedSoundScriptsBegin() const {
		return _precachedSoundScripts.begin();
	}
	inline std::vector<std::string>::const_iterator PrecachedSoundScriptsEnd() const {
		return _precachedSoundScripts.end();
	}
	void SetPrecachedSoundScripts(std::vector<std::string>&& soundScripts);
	void AddPrecachedSoundScript(const std::string& soundScript);

	inline bool AutoPrecacheSounds() const {
		return _autoprecachedSounds;
	}
	inline void SetAutoPrecacheSounds(bool b) {
		_autoprecachedSounds = b;
	}
	inline bool AutoPrecacheSoundScripts() const {
		return _autoprecachedSoundScripts;
	}
	inline void SetAutoPrecacheSoundScripts(bool b) {
		_autoprecachedSoundScripts = b;
	}

	bool IsClassifyDefined() const {
		return _classify.has_value();
	}
	int Classify() const {
		return _classify.value_or(0);
	}
	void SetClassify(int classify) {
		_classify = classify;
	}

	bool IsBloodDefined() const {
		return _bloodColor.has_value();
	}
	int BloodColor() const {
		return _bloodColor.value_or(-1);
	}
	void SetBloodColor(int bloodColor) {
		_bloodColor = bloodColor;
	}

	const EntTemplate::HitGroupToBlood& GetHitGroupToBlood() const {
		return _hitGroupToBlood;
	}
	void SetHitGroupToBlood(EntTemplate::HitGroupToBlood&& hitGroupToBlood) {
		_hitGroupToBlood = std::move(hitGroupToBlood);
	}

	bool IsHealthDefined() const {
		return _health.IsDefined();
	}
	const SkillBasedValue& GetHealth() const {
		return _health;
	}
	void SetHealth(SkillBasedValue&& health) {
		_health = std::move(health);
	}

	bool IsFielfOfViewDefined() const {
		return _fieldOfView.has_value();
	}
	float FieldOfView() const {
		return _fieldOfView.value_or(0.0f);
	}
	void SetFieldOfView(float fieldOfView) {
		_fieldOfView = fieldOfView;
	}

	bool IsSizeDefined() const {
		return _size.has_value();
	}
	Vector MinSize() const {
		return _size.value_or(ObjectSize()).mins;
	}
	Vector MaxSize() const {
		return _size.value_or(ObjectSize()).maxs;
	}
	void SetSize(const Vector& minSize, const Vector& maxSize) {
		_size = ObjectSize(minSize, maxSize);
	}

	bool IsCollisionBoxDefined() const {
		return _collisionBox.has_value();
	}
	Vector CollisionBoxMin() const {
		return _collisionBox.value_or(ObjectSize()).mins;
	}
	Vector CollisionBoxMax() const {
		return _collisionBox.value_or(ObjectSize()).maxs;
	}
	void SetCollisionBox(const Vector& minSize, const Vector& maxSize)
	{
		_collisionBox = ObjectSize(minSize, maxSize);
	}

	bool IsSizeForGrappleDefined() const {
		return _sizeForGrapple.has_value();
	}
	int SizeForGrapple() const {
		return _sizeForGrapple.value_or(0);
	}
	void SetSizeForGrapple(int sizeForGrapple) {
		_sizeForGrapple = sizeForGrapple;
	}

	bool IsMaterialDefined() const {
		return _material.has_value();
	}
	char GetMaterial() const {
		return _material.value_or(0);
	}
	void SetMaterial(char m) {
		_material = m;
	}

	const char* SpeechPrefix() const;
	void SetSpeechPrefix(const std::string& speechPrefix) {
		_speechPrefix = speechPrefix;
	}

	SquadCapabilities GetSquadCapabilities() const {
		return _squadCapabilities;
	}
	void SetSquadCapabilities(const SquadCapabilities& caps) {
		_squadCapabilities = caps;
	}

	bool IsOpenDoorCapabilityDefined() const {
		return !indeterminate(_openDoorCapability);
	}
	bool CanOpenDoors() const {
		return (bool)_openDoorCapability;
	}
	void SetCanOpenDoors(bool enable) {
		_openDoorCapability = enable;
	}

	CheckMeleeAttack GetCheckMeleeAttack1() const {
		return _checkMeleeAttack1;
	}
	void SetCheckMeleeAttack1(const CheckMeleeAttack& check) {
		_checkMeleeAttack1 = check;
	}

	CheckMeleeAttack GetCheckMeleeAttack2() const {
		return _checkMeleeAttack2;
	}
	void SetCheckMeleeAttack2(const CheckMeleeAttack& check) {
		_checkMeleeAttack2 = check;
	}

	const TraceHullAttack* GetTraceHullAttackForEvent(int eventIndex) const {
		auto it = _traceHullAttacks.find(eventIndex);
		if (it == _traceHullAttacks.end())
			return nullptr;
		return &it->second;
	}

	void SetTraceHullAttackForEvent(int eventIndex, const TraceHullAttack& attack) {
		_traceHullAttacks[eventIndex] = attack;
	}

	const LeapAttack& GetLeapAttack() const {
		return _leapAttack;
	}
	void SetLeapAttack(const LeapAttack& leapAttack) {
		_leapAttack = leapAttack;
	}

	std::pair<std::vector<TraceAttackRule>::const_iterator, std::vector<TraceAttackRule>::const_iterator> TraceAttackRulesRange() const;
	void SetTraceAttackRules(std::vector<TraceAttackRule>&& traceAttackRules);
	bool HasCustomTraceAttackRules() const {
		return _traceAttackRulesDefined;
	}

	std::pair<std::vector<TakeDamageRule>::const_iterator, std::vector<TakeDamageRule>::const_iterator> TakeDamageRulesRange() const;
	void SetTakeDamageRules(std::vector<TakeDamageRule>&& takeDamageRules);
	bool HasCustomTakeDamageRules() const {
		return _takeDamageRulesDefined;
	}

	const ChildrenInfo& GetChildrenInfo() const {
		return _childrenInfo;
	}
	void SetChildrenInfo(ChildrenInfo&& childrenInfo) {
		_childrenInfo = std::move(childrenInfo);
	}

	const DropItemSet& GetLootDrop() const {
		return _lootDrop;
	}
	void SetLootDrop(DropItemSet&& dropItemSet) {
		_lootDrop = std::move(dropItemSet);
	}

	const optional<std::vector<EquipmentItem>>& GetEquipmentDrop() const {
		return _equipmentDrop;
	}
	void SetEquipmentDrop(std::vector<EquipmentItem>&& equipmentDrop) {
		_equipmentDrop = std::move(equipmentDrop);
	}

	PainSoundRule GetPainSoundRule() const {
		return _painSoundRule;
	}
	void SetPainSoundRule(const PainSoundRule& rule) {
		_painSoundRule = rule;
	}
	void UpdatePainSoundRule(::PainSoundRule& rule) const;

	void SetSkillReplacement(const char* name, const SkillReplacement& replacement);
	const SkillReplacement* GetSkillReplacement(const char* name) const;

	void SetDisplayName(std::string&& name);
	void SetDisplayName(const char* name);
	const char* GetDisplayName() const;

	void SetProjectileParams(const Projectile& projectileParams) {
		_projectile = projectileParams;
	}
	const Projectile& GetProjectileParams() const {
		return _projectile;
	}

	void SetPickupHudSprite(const char* name) {
		_pickupHudSprite = name;
	}
	const char* GetPickupHudSprite() const {
		return _pickupHudSprite.empty() ? nullptr : _pickupHudSprite.c_str();
	}

	void SetPickupSuitSentence(const char* name) {
		_pickupSuitSentence = name;
	}
	const char* GetPickupSuitSentence() const {
		return _pickupSuitSentence.empty() ? nullptr : _pickupSuitSentence.c_str();
	}
	void SetPickupSuitSentenceInterval(float value) {
		_pickupSuitSentenceInterval = value;
	}
	float GetPickupSuitSentenceInterval() const {
		return _pickupSuitSentenceInterval;
	}

	const SupplyInfo& GetSupplyInfo() const {
		return _supplyInfo;
	}
	void SetSupplyInfo(SupplyInfo&& supplyInfo) {
		_supplyInfo = std::move(supplyInfo);
	}

	const PassiveRegeneration& GetPassiveRegenerationRules() const {
		return _passiveRegeneration;
	}
	void SetPassiveRegenerationRules(const PassiveRegeneration& passiveRegeneration) {
		_passiveRegeneration = passiveRegeneration;
	}

	const ActiveRegeneration& GetActiveRegenerationRules() const {
		return _activeRegeneration;
	}
	void SetActiveRegenerationRules(const ActiveRegeneration& activeRegeneration) {
		_activeRegeneration = activeRegeneration;
	}

	const SkillBasedValue& GetRegenerationResourceAmount() const {
		return _regenResourceAmount;
	}
	void SetRegenerationResourceAmount(const SkillBasedValue& amount) {
		_regenResourceAmount = amount;
	}

	const PowerShield& GetPowerShield() const {
		return _powerShield;
	}
	void SetPowerShield(PowerShield&& powerShield) {
		_powerShield = std::move(powerShield);
	}

	const Cloaking& GetCloaking() const {
		return _cloaking;
	}
	void SetCloaking(Cloaking&& cloaking) {
		_cloaking = std::move(cloaking);
	}

	const Jumping& GetJumping() const {
		return _jumping;
	}
	void SetJumping(Jumping&& jumping) {
		_jumping = std::move(jumping);
	}

	const NPCBehavior& GetNPCBehavior() const {
		return _npcBehavior;
	}
	void SetNPCBehavior(NPCBehavior&& behavior) {
		_npcBehavior = std::move(behavior);
	}

	bool IsSoundMaskDefined() const {
		return _soundMask.has_value();
	}
	int GetSoundMask() const {
		return _soundMask.value_or(0);
	}
	SoundMaskOp GetSoundMaskOp() const {
		return _soundMaskOp;
	}
	void SetSoundMask(int soundMask, SoundMaskOp op) {
		_soundMask = soundMask;
		_soundMaskOp = op;
	}

	const GibDisposition& GetGibDisposition() const {
		return _gibDisposition;
	}
	void SetGibDisposition(GibDisposition&& gibDisposition) {
		_gibDisposition = std::move(gibDisposition);
	}

	const std::vector<WeaponDefinition>& GetWeaponDefinitions() const {
		return _weaponsDefinitions;
	}
	void SetWeaponDefinitions(std::vector<WeaponDefinition>&& weaponDefinitions) {
		_weaponsDefinitions = std::move(weaponDefinitions);
	}
private:
	mutable std::string tempString;
	std::map<std::string, std::string> _soundScripts;
	std::map<std::string, std::string> _visuals;
	std::string _ownVisual;
	std::string _gibVisual;

	std::map<std::string, std::string> _soundReplacements;
	std::vector<std::string> _precachedSounds;
	std::vector<std::string> _precachedSoundScripts;
	bool _autoprecachedSounds = false;
	bool _autoprecachedSoundScripts = false;

	optional<int> _classify;
	optional<int> _bloodColor;
	HitGroupToBlood _hitGroupToBlood;
	SkillBasedValue _health;
	optional<float> _fieldOfView;
	optional<ObjectSize> _size;
	optional<ObjectSize> _collisionBox;
	optional<short> _sizeForGrapple;
	optional<char> _material;

	std::string _speechPrefix;
	SquadCapabilities _squadCapabilities;
	tribool _openDoorCapability;

	CheckMeleeAttack _checkMeleeAttack1;
	CheckMeleeAttack _checkMeleeAttack2;
	std::map<int, TraceHullAttack> _traceHullAttacks;
	LeapAttack _leapAttack;

	std::vector<TraceAttackRule> _traceAttackRules;
	bool _traceAttackRulesDefined = false;

	std::vector<TakeDamageRule> _takeDamageRules;
	bool _takeDamageRulesDefined = false;

	ChildrenInfo _childrenInfo;

	DropItemSet _lootDrop;
	optional<std::vector<EquipmentItem>> _equipmentDrop;

	PainSoundRule _painSoundRule;

	std::unordered_map<std::string, SkillReplacement> _skillReplacements;

	std::string _displayName;

	Projectile _projectile;

	std::string _pickupHudSprite;

	fixed_string<CBSENTENCENAME_MAX + 1> _pickupSuitSentence;
	float _pickupSuitSentenceInterval{-1.0f};

	SupplyInfo _supplyInfo;

	PassiveRegeneration _passiveRegeneration;
	ActiveRegeneration _activeRegeneration;

	SkillBasedValue _regenResourceAmount;

	PowerShield _powerShield;

	Cloaking _cloaking;

	Jumping _jumping;

	NPCBehavior _npcBehavior;

	optional<int> _soundMask;
	SoundMaskOp _soundMaskOp{SoundMaskOp::Replace};

	GibDisposition _gibDisposition;

	std::vector<WeaponDefinition> _weaponsDefinitions;
};

class EntTemplateSystem : public JSONConfig
{
public:
	void SetSoundScriptSystem(SoundScriptSystem* soundScriptSystem) {
		_soundScriptSystem = soundScriptSystem;
	}
	void SetVisualSystem(VisualSystem* visualSystem) {
		_visualSystem = visualSystem;
	}
	bool AddTemplateFromJsonValue(const rapidjson::Value& allTemplatesJsonValue, const char* name, const rapidjson::Value& value, const char* fileName, std::vector<std::string> inheritanceChain = std::vector<std::string>());
	void AddTemplateFromJsonValue(const char* name, const rapidjson::Value& value, const char* fileName);
	const EntTemplate* GetTemplate(const char* name);
	void EnsureVisualReplacementForTemplate(const char* templateName, const char* visualName);
	void EnsureSoundScriptReplacementForTemplate(const char* templateName, const char* soundScriptName);

	typedef std::map<std::string, EntTemplate, CaseInsensitiveCompare> EntityTemplateMap;
	EntityTemplateMap::const_iterator EntityTemplatesBegin() const {
		return _entTemplates.cbegin();
	}
	EntityTemplateMap::const_iterator EntityTemplatesEnd() const {
		return _entTemplates.cend();
	}
protected:
	const char* Schema() const override;
	bool ReadFromDocument(const rapidjson::Document& document, const char* fileName) override;
private:
	void AddTemplateFromJsonValueImpl(const std::string& templateName, const rapidjson::Value& value, EntTemplate& entTemplate, const char* fileName);
	EntityTemplateMap _entTemplates;
	std::string _temp;

	SoundScriptSystem* _soundScriptSystem = nullptr;
	VisualSystem* _visualSystem = nullptr;
};

extern EntTemplateSystem g_EntTemplateSystem;

#endif
