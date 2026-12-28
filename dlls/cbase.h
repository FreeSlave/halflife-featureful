/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#pragma once
#if !defined(CBASE_H)
#define CBASE_H

#include <cstdint>
#include "extdll.h"
#include "util.h"
#include "soundscripts.h"
#include "visuals.h"
#include "grapple_target.h"
#include "classify.h"
#include "dmg_types.h"
#include "gib.h"
#include "relationship.h"
#include "optional.h"
#include "damageinfo.h"
#include "skillbasedvalue.h"
#include <type_traits>
/*

Class Hierachy

CBaseEntity
	CBaseDelay
		CBaseToggle
			CBaseItem
			CBaseMonster
				CBaseCycler
				CBasePlayer
				CBaseGroup
*/
#define		MAX_PATH_SIZE	10 // max number of nodes available for a path.

// These are caps bits to indicate what an object's capabilities (currently used for save/restore and level transitions)
#define		FCAP_CUSTOMSAVE				0x00000001
#define		FCAP_ACROSS_TRANSITION			0x00000002		// should transfer between transitions
#define		FCAP_MUST_SPAWN				0x00000004		// Spawn after restore
#define		FCAP_DONT_SAVE				0x80000000		// Don't save this
#define		FCAP_IMPULSE_USE			0x00000008		// can be used by the player
#define		FCAP_CONTINUOUS_USE			0x00000010		// can be used by the player
#define		FCAP_ONOFF_USE				0x00000020		// can be used by the player
#define		FCAP_DIRECTIONAL_USE			0x00000040		// Player sends +/- 1 when using (currently only tracktrains)
#define		FCAP_MASTER				0x00000080		// Can be used to "master" other entities (like multisource)

#define		FCAP_ONLYDIRECT_USE			0x00000100 // Only direct use, from sohl
#define		FCAP_ONLYVISIBLE_USE		0x00000200 // Don't use through walls

// UNDONE: This will ignore transition volumes (trigger_transition), but not the PVS!!!
#define		FCAP_FORCE_TRANSITION		0x00000080		// ALWAYS goes across transitions

enum
{
	PLAYER_USE_POLICY_DEFAULT = 0,
	PLAYER_USE_POLICY_DIRECT,
	PLAYER_USE_POLICY_VISIBLE,
};

enum
{
	HANDLE_TINY_CREATURES_DEFAULT = 0,
	HANDLE_TINY_CREATURES_CRUSH,
	HANDLE_TINY_CREATURES_DONTCOLLIDE,
};

#include "saverestore.h"
#include "schedule.h"

#if !defined(MONSTEREVENT_H)
#include "monsterevent.h"
#endif

// C functions for external declarations that call the appropriate C++ methods

#include "exportdef.h"

extern "C" EXPORT int GetEntityAPI( DLL_FUNCTIONS *pFunctionTable, int interfaceVersion );
extern "C" EXPORT int GetEntityAPI2( DLL_FUNCTIONS *pFunctionTable, int *interfaceVersion );
extern "C" EXPORT int GetNewDLLFunctions( NEW_DLL_FUNCTIONS* pFunctionTable, int* interfaceVersion );

// TODO: replace this by actual definitions from physint.h
typedef void *server_physics_api_t;
typedef void *physics_interface_t;
extern "C" EXPORT int Server_GetPhysicsInterface( int version, server_physics_api_t *api, physics_interface_t *interface );
extern bool g_fIsXash3D;
extern bool g_hasCorrectShouldCollide;

extern int DispatchSpawn( edict_t *pent );
CBaseEntity* DispatchSpawnAutoClean(CBaseEntity* pEntity);
extern void DispatchKeyValue( edict_t *pentKeyvalue, KeyValueData *pkvd );
extern void DispatchTouch( edict_t *pentTouched, edict_t *pentOther );
extern void DispatchUse( edict_t *pentUsed, edict_t *pentOther );
extern void DispatchThink( edict_t *pent );
extern void DispatchBlocked( edict_t *pentBlocked, edict_t *pentOther );
extern void DispatchSave( edict_t *pent, SAVERESTOREDATA *pSaveData );
extern int DispatchRestore( edict_t *pent, SAVERESTOREDATA *pSaveData, int globalEntity );
extern void DispatchObjectCollsionBox( edict_t *pent );
extern void SaveWriteFields( SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount );
extern void SaveReadFields( SAVERESTOREDATA *pSaveData, const char *pname, void *pBaseData, TYPEDESCRIPTION *pFields, int fieldCount );
extern void SaveGlobalState( SAVERESTOREDATA *pSaveData );
extern void RestoreGlobalState( SAVERESTOREDATA *pSaveData );
extern void ResetGlobalState();

typedef enum
{
	USE_OFF = 0,
	USE_ON = 1,
	USE_SET = 2,
	USE_TOGGLE = 3
} USE_TYPE;

const char* UseTypeToString(USE_TYPE useType);
extern void FireTargets( const char *targetName, CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType = USE_TOGGLE, float value = 0.0f, bool (*FilterEntities)(CBaseEntity*, CBaseEntity *, CBaseEntity *, USE_TYPE, float) = nullptr );
extern void KillTargets( const char *targetName );

const char* GetRealProjectileClassname(const char* projectileName, int& variant);

typedef void(CBaseEntity::*BASEPTR)();
typedef void(CBaseEntity::*ENTITYFUNCPTR)( CBaseEntity *pOther );
typedef void(CBaseEntity::*USEPTR)( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

class CBaseEntity;
class CBaseAnimating;
class CBaseToggle;
class CBaseMonster;
class CBasePlayerWeapon;
class CBasePlayerAmmo;
class CSquadMonster;

struct EntTemplate;

struct KilledResult
{
private:
	bool _gibbed = false;
public:
	KilledResult& SetGibbed() {
		_gibbed = true;
		return *this;
	}
	bool Gibbed() const {
		return _gibbed;
	}
};

struct TakeDamageResult
{
private:
	enum
	{
		TOOK_DAMAGE_TO_HEALTH = (1 << 0),
		GOT_LIGHT_DAMAGE = (1 << 1),
		GOT_HEAVY_DAMAGE = (1 << 2),
		WAS_ALREADY_DEAD = (1 << 3),
		DEATH_PREVENTED = (1 << 4)
	};
	int _flags = 0;
	optional<KilledResult> _killedResult;
public:
	inline TakeDamageResult& SetTookDamageToHealth() {
		_flags |= TOOK_DAMAGE_TO_HEALTH;
		return *this;
	}
	inline bool TookDamageToHealth() const {
		return (_flags & TOOK_DAMAGE_TO_HEALTH) != 0;
	}

	inline TakeDamageResult& SetKilledResult(const KilledResult& killedResult) {
		_killedResult = killedResult;
		return *this;
	}
	inline bool Killed() const {
		return _killedResult.has_value();
	}
	inline KilledResult GetKilledResult() const {
		return _killedResult.has_value() ? *_killedResult : KilledResult();
	}

	inline TakeDamageResult& SetGotLightDamage() {
		_flags |= GOT_LIGHT_DAMAGE;
		return *this;
	}
	inline bool GotLightDamage() const {
		return (_flags & GOT_LIGHT_DAMAGE) != 0;
	}

	inline TakeDamageResult& SetGotHeavyDamage() {
		_flags |= GOT_HEAVY_DAMAGE;
		return *this;
	}
	inline bool GotHeavyDamage() const {
		return (_flags & GOT_HEAVY_DAMAGE) != 0;
	}

	inline TakeDamageResult& SetWasAlreadyDead() {
		_flags |= WAS_ALREADY_DEAD;
		return *this;
	}
	inline bool WasAlreadyDead() const {
		return (_flags & WAS_ALREADY_DEAD) != 0;
	}

	inline TakeDamageResult& SetDeathPrevented() {
		_flags |= DEATH_PREVENTED;
		return *this;
	}
	inline bool DeathPrevented() const {
		return (_flags & DEATH_PREVENTED) != 0;
	}
};

struct ChildVariantHandle
{
	const char* classname;
	const std::map<std::string, std::string>* parameters = nullptr;
};

struct ProjectileParameters
{
	ProjectileParameters(const char* name, const Vector& pos, const Vector& ang, const Vector& dir, CBaseEntity* owner):
		classname(name), origin(pos), angles(ang), direction(dir), pOwner(owner) {}
	// For projectiles that don't need the direction set, just the angle and the speed:
	ProjectileParameters(const char* name, const Vector& pos, const Vector& ang, float speed, CBaseEntity* owner):
		classname(name), origin(pos), angles(ang), pOwner(owner), speedOverride(speed) {}
	ProjectileParameters(const char* name, const Vector& pos, const Vector& ang, const Vector& dir, CBaseEntity* owner, const EntityOverrides& overrides):
		classname(name), origin(pos), angles(ang), direction(dir), pOwner(owner), entityOverrides(overrides) {}
	ProjectileParameters(const char* name, const Vector& pos, const Vector& ang, const Vector& dir, float speed, CBaseEntity* owner, const EntityOverrides& overrides):
		classname(name), origin(pos), angles(ang), direction(dir), pOwner(owner), entityOverrides(overrides), speedOverride(speed) {}
	ProjectileParameters() {}

	const char* classname{nullptr};
	Vector origin;
	Vector angles;
	Vector direction;
	CBaseEntity* pOwner = nullptr;
	int variant{0};
	EntityOverrides entityOverrides{};
	float speedOverride{0.0f};
	CBaseEntity* pLauncher = nullptr;
	optional<float> time;
	float damageOverride{0.0f};
	Vector up{0.0f, 0.0f, 1.0f};
};

struct TraceHullAttackParams
{
	float distance = 70.0f;
	optional<float> height;
	Vector punchAngle{};
	float knockForward = 0.0f;
	float knockRight = 0.0f;
	float knockUp = 0.0f;
	bool knockPlayerOnly = false;
	bool skipAllies = false;
	bool useAimVectors = true;
	bool allowRetry = true;
	DamageInfo damageInfo{0.0f, DMG_SLASH};
	bool spawnBlood = false;
	optional<Vector> bloodOrigin;
	float verticalDistance = 0.0f;

	const char* hitSoundScript = nullptr;
	const char* missSoundScript = nullptr;
	const char* soundScript = nullptr;
	float soundScriptChance = 1.0f;

	optional<int> combatVolume;
};

#define SF_ITEM_TOUCH_ONLY 128
#define SF_ITEM_USE_ONLY 256 //  ITEM_USE_ONLY = BUTTON_USE_ONLY = DOOR_USE_ONLY!!!

#define SF_ITEM_NO_INSTANT_DROP (1 << 26)
#define SF_ITEM_DONT_TRANSIT_ACROSS_LEVELS (1 << 27)
#define SF_ITEM_NOFALL ( 1 << 28 )
#define SF_ITEM_FIX_PHYSICS ( 1 << 29 )
#define	SF_NORESPAWN	( 1 << 30 )// !!!set this bit on guns and stuff that should never respawn.

enum
{
	DID_NOT_GET_ITEM,
	GOT_NEW_ITEM,
	GOT_DUP_ITEM
};

//
// EHANDLE. Safe way to point to CBaseEntities who may die between frames
//
class EHANDLE
{
private:
	edict_t *m_pent;
	int m_serialnumber;
public:
	edict_t *Get();
	edict_t *Set( edict_t *pent );

	operator int ();

	operator CBaseEntity *();

	CBaseEntity *operator = ( CBaseEntity *pEntity );
	CBaseEntity *operator ->();

	template <typename T = CBaseEntity>
	T* Entity()
	{
		return static_cast<T*>(operator CBaseEntity*());
	}
};

enum class RegenResult
{
	NotApplicaple,
	Disallowed,
	Delayed,
	Waiting,
	NoResource,
	Applied
};

//
// Base Entity.  All entity types derive from this
//
class CBaseEntity 
{
public:
	// Constructor.  Set engine to use C/C++ callback functions
	// pointers to engine data
	entvars_t *pev;		// Don't need to save/restore this pointer, the engine resets it

	// path corners
	CBaseEntity *m_pGoalEnt;// path corner we are heading towards
	CBaseEntity *m_pLink;// used for temporary link-list operations. 

	byte m_EFlags;

	virtual bool	CalcPosition( CBaseEntity *pLocus, Vector* outResult )	{ *outResult = pev->origin; return true; }
	virtual bool	CalcVelocity( CBaseEntity *pLocus, Vector* outResult )	{ *outResult = pev->velocity; return true; }
	virtual bool	CalcRatio( CBaseEntity *pLocus, float* outResult )	{ *outResult = 0; return true; }

	// initialization functions
	virtual void Spawn() { return; }
	virtual void Precache() { return; }
	virtual void PrecacheEntTemplateResources();
	void PrecacheChildren(const char* childDefaultClassname, bool reverseRelationship, Vector *vecMin = nullptr, Vector *vecMax = nullptr);
	ChildVariantHandle SelectChildVariant(const char* childDefaultClassname);
	void FillKeyValues(const string_t* keys, const string_t* values, int keyValueCount);
	void FillKeyValues(const std::map<std::string, std::string>* parameters);
	virtual bool IsEnabledInMod() { return true; }
	virtual void PreEntvarsKeyvalue( KeyValueData* pkvd ) { pkvd->fHandled = false; }
	virtual void KeyValue( KeyValueData* pkvd );
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	virtual int ObjectCaps() { return FCAP_ACROSS_TRANSITION; }
	virtual void Activate() {}

	// Setup the object->object collision box (pev->mins / pev->maxs is the object->world collision box)
	virtual void SetObjectCollisionBox();
	void SetMyObjectCollisionBox(const Vector& defaultMins, const Vector& defaultMaxs);

	// Classify - returns the type of group (i.e, "houndeye", or "human military" so that monsters with different classnames
	// still realize that they are teammates. (overridden for monsters that form groups)
	virtual int Classify() { return DefaultClassify(); }
	virtual int DefaultClassify() { return CLASS_NONE; }
	virtual int IRelationship( CBaseEntity *pTarget );
	virtual void DeathNotice( entvars_t *pevChild ) {}// monster maker children use this to tell the monster maker that they have died.

	static TYPEDESCRIPTION m_SaveData[];

	DamageInfo HandleTraceAttack(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo, Vector vecDir, TraceResult *ptr);
	virtual DamageInfo DefaultHandleTraceAttack(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo, Vector vecDir, TraceResult *ptr) { return inputDamageInfo; }
	virtual void TraceAttack( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& damageInfo, Vector vecDir, TraceResult *ptr);
	void ApplyTraceAttack( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& damageInfo, Vector vecDir, TraceResult *ptr );
	bool BloodEffect(const DamageInfo& damageInfo, const Vector& vecOrigin, const Vector& vecDir, const TraceResult* ptr);
	bool BloodEffect(const DamageInfo& damageInfo, const Vector& vecDir, const TraceResult* ptr) {
		return BloodEffect(damageInfo, ptr->vecEndPos, vecDir, ptr);
	}
	bool SendBloodEffect(const Vector& vecOrigin, const Vector& vecDir, int bloodColor, int amount, int params = 0);
	virtual DamageInfo DefaultTransformDamageInfo(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo) { return inputDamageInfo; }
	DamageInfo TransformDamageInfo(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo);
	float TransformDamageToShield(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo);
	virtual TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& damageInfo );
	virtual int TakeHealth( CBaseEntity* pHealer, float flHealth, int healType );
	virtual int TakeArmor( CBaseEntity* pCharger, float flArmor, int flags = 0 ) { return 0; }
	virtual KilledResult Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib );
	virtual int BloodColor() { return DONT_BLEED; }
	virtual void TraceBleed( float flDamage, const Vector& vecDir, const TraceResult *ptr, int bitsDamageType, int bloodColor );
	virtual bool IsTriggered( CBaseEntity *pActivator ) {return true; }
	virtual CBaseAnimating *MyAnimatingPointer() { return nullptr; }
	virtual CBaseToggle *MyTogglePointer() { return nullptr; }
	virtual CBaseMonster *MyMonsterPointer() { return nullptr; }
	virtual CSquadMonster *MySquadMonsterPointer() { return nullptr; }
	virtual	int GetToggleState() { return TS_AT_TOP; }
	virtual void AddPoints( int score, bool bAllowNegativeScore ) { AddFloatPoints((float)score, bAllowNegativeScore); }
	virtual void AddPointsToTeam( int score, bool bAllowNegativeScore ) {}
	virtual int AddPlayerItem( CBasePlayerWeapon *pItem ) { return DID_NOT_GET_ITEM; }
	virtual bool RemovePlayerItem( CBasePlayerWeapon *pItem ) { return false; }
	virtual int GiveAmmo( int iAmount, const char *szName ) { return -1; }
	virtual float GetDelay() { return 0; }
	virtual bool IsMoving() { return pev->velocity != g_vecZero; }
	virtual void OverrideReset() {}
	virtual int DamageDecal( int bitsDamageType );
	// This is ONLY used by the node graph to test movement through a door
	virtual void SetToggleState( int state ) {}
	virtual bool OnControls( entvars_t *pev ) { return false; }
	virtual bool IsAlive() { return IsFullyAlive(); }
	virtual bool IsFullyAlive() { return (pev->deadflag == DEAD_NO) && pev->health > 0; } // IsAlive returns true for DEAD_DYING monsters. Use this when checking if monster is not dead and not dying
	virtual bool IsBSPModel() { return pev->solid == SOLID_BSP || pev->movetype == MOVETYPE_PUSHSTEP; }
	bool IsBrushModel();
	virtual bool ReflectGauss() { return ( IsBSPModel() && !pev->takedamage ); }
	virtual bool HasTarget( string_t targetname ) { return FStrEq(STRING(targetname), STRING(pev->target) ); }
	virtual bool IsInWorld();
	virtual	bool IsPlayer() { return false; }
	virtual bool IsNetClient() { return false; }
	virtual const char *TeamID() { return ""; }

	//virtual void SetActivator( CBaseEntity *pActivator ) {}
	virtual CBaseEntity *GetNextTarget();
	
	// fundamental callbacks
	void ( CBaseEntity ::*m_pfnThink )( void );
	void ( CBaseEntity ::*m_pfnTouch )( CBaseEntity *pOther );
	void ( CBaseEntity ::*m_pfnUse )( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void ( CBaseEntity ::*m_pfnBlocked )( CBaseEntity *pOther );

	virtual void Think() { if( m_pfnThink ) ( this->*m_pfnThink )(); }
	virtual void Touch( CBaseEntity *pOther ) { if( m_pfnTouch ) (this->*m_pfnTouch)( pOther ); }
	virtual void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
	{ 
		if( m_pfnUse )
			( this->*m_pfnUse )( pActivator, pCaller, useType, value );
	}
	virtual void Blocked( CBaseEntity *pOther ) { if( m_pfnBlocked ) ( this->*m_pfnBlocked )( pOther ); }
	virtual bool ShouldCollide(CBaseEntity* pOther) {
		if (IsTinyCreature())
			return pOther->ShouldCollideWithTinyCreatures();
		return true;
	}
	virtual bool ShouldCollideWithCorpses() { return true; }
	virtual bool ShouldCollideWithTinyCreatures() { return true; }

	string_t m_entTemplate;
	string_t m_ownerEntTemplate;
	string_t m_objectHint; // the name of the spritehint template
	string_t m_displayName;

	// Don't save those:
	const EntTemplate* m_cachedEntTemplate;
	const EntTemplate* m_cachedOwnerEntTemplate;
	bool m_entTemplateChecked;
	bool m_ownerEntTemplateChecked;

	void SetEntTemplate(string_t templateName)
	{
		m_entTemplate = templateName;
		m_cachedEntTemplate = nullptr;
		m_entTemplateChecked = false;
	}

	int PRECACHE_SOUND(const char* soundName);
	static int PRECACHE_SOUND(const char* soundName, const EntTemplate* entTemplate);

	bool EmitSoundDyn( int channel, const char *sample, float volume, float attenuation, int flags, int pitch );
	bool EmitSound( int channel, const char *sample, float volume, float attenuation );
	void EmitAmbientSound( const Vector &vecOrigin, const char *sample, float vol, float attenuation, int iFlags, int pitch );
	void StopSound( int channel, const char* sample );

	static const char* GetSoundScriptNameForTemplate(const char* name, const EntTemplate* entTemplate);
	const char* GetSoundScriptNameForMyTemplate(const char* name, string_t* usedTemplate = nullptr);
	const SoundScript* GetSoundScript(const char* name);
	bool EmitSoundScript(const SoundScript* soundScript, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScript(const char* name, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScriptWithOptionalSampleOverride(const char* name, string_t sample, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScriptSelectedSample(const SoundScript* soundScript, int sampleIndex, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScriptSelectedSample(const SoundScript* soundScript, const char* sample, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScriptSelectedSample(const char* name, int sampleIndex, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	bool EmitSoundScriptSelectedSample(const char* name, const char* sample, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	void StopSoundScript(const SoundScript* soundScript);
	void StopSoundScript(const char* name);
	void StopSoundScriptSelectedSample(const SoundScript* soundScript, int sampleIndex);
	void StopSoundScriptSelectedSample(const SoundScript* soundScript, const char* sample);
	void StopSoundScriptSelectedSample(const char* name, int sampleIndex);
	void StopSoundScriptSelectedSample(const char* name, const char* sample);
	void EmitSoundScriptAmbient(const Vector& vecOrigin, const SoundScript* soundScript, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	void EmitSoundScriptAmbient(const Vector& vecOrigin, const char* name, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride(), int flags = 0);
	void PrecacheSoundScript(const SoundScript& soundScript);
	void RegisterAndPrecacheSoundScriptByName(const char* name, const SoundScript& defaultSoundScript);
	void RegisterAndPrecacheSoundScript(const NamedSoundScript& defaultSoundScript);
	void RegisterAndPrecacheSoundScript(const char* derivative, const char* base, const SoundScript& defaultSoundScript, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride());
	void RegisterAndPrecacheSoundScript(const char* derivative, const NamedSoundScript& defaultSoundScript, const SoundScriptParamOverride paramsOverride = SoundScriptParamOverride());

	static const char* GetVisualNameForTemplate(const char* name, const EntTemplate* entTemplate);
	const char* GetVisualNameForMyTemplate(const char* name, string_t* usedTemplate = nullptr);
	const Visual* GetVisual(const char* name);
	const Visual* RegisterVisual(const NamedVisual& defaultVisual, bool precache = true, string_t* usedTemplate = nullptr);
	void RegisterVisualAsMineOwn(const NamedVisual& visual);
	void AssignEntityOverrides(EntityOverrides entityOverrides);
	EntityOverrides GetProjectileOverrides();

	int OverridenRenderProps();
	virtual void ApplyDefaultRenderProps(int overridenRenderProps) {}
	void ApplyVisual(const Visual* visual, const char* modelOverride = nullptr);
	void ApplyVisual(const Visual* visual, const char* modelOverride, int alreadyOverriden);
	void ApplyVisualWithOwn(const Visual* visual);

	static const EntTemplate* GetCacheableEntTemplate(entvars_t* pev, string_t templateName, const EntTemplate*& entTemplate, bool& templateChecked, bool checkByClassname);
	const EntTemplate* GetMyEntTemplate();
	string_t GetMyTemplateName();
	const EntTemplate* GetOwnerEntTemplate();
	bool ShouldAutoPrecacheSounds();

	void SetMyHealth();
	const Visual* MyOwnVisual();
	const char* MyOwnModel();
	void SetMyModel();
	void PrecacheRegenAndPowerShield();
	void PrecacheEntityResources();
	void PrecacheEntityResourcesWithOwnVisual(const NamedVisual &visual);

	// allow engine to allocate instance data
	void *operator new( size_t stAllocateBlock, entvars_t *pev )
	{
		return (void *)ALLOC_PRIVATE( ENT( pev ), stAllocateBlock );
	};

	// don't use this.
#if _MSC_VER >= 1200 // only build this code if MSVC++ 6.0 or higher
	void operator delete( void *pMem, entvars_t *pev )
	{
		pev->flags |= FL_KILLME;
	};
#endif

	virtual void UpdateOnRemove();

	// common member functions
	void EXPORT SUB_Remove();
	void EXPORT SUB_DoNothing();
	void EXPORT SUB_StartFadeOut ();
	void EXPORT SUB_FadeOut();
	void EXPORT SUB_CallUseToggle() { this->Use( this, this, USE_TOGGLE, 0 ); }
	bool ShouldToggle( USE_TYPE useType, bool currentState );
	void FireBullets(unsigned int cShots, const Vector& vecSrc, const Vector& vecDirShooting, const Vector& vecSpread, float flDistance, float flDamage, int iTracerFreq = 4, entvars_t *pevAttacker = nullptr);
	void FireBullets(unsigned int cShots, const Vector& vecSrc, const Vector& vecDirShooting, const Vector& vecSpread, float flDistance, const DamageInfo& damageInfo, int iTracerFreq = 4, entvars_t *pevAttacker = nullptr);
	Vector FireBulletsPlayer( unsigned int cShots, Vector  vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, const DamageInfoPatch& damageInfoPatch, float flRangeModifier, int iTracerFreq = 4, entvars_t *pevAttacker = NULL, int shared_rand = 0 );

	virtual CBaseEntity *Respawn() { return NULL; }

	void SUB_UseTargets( CBaseEntity *pActivator, USE_TYPE useType = USE_TOGGLE, float value = 0.0f );
	// Do the bounding boxes of these two intersect?
	bool Intersects( CBaseEntity *pOther );
	void MakeDormant();
	bool IsDormant();

	static CBaseEntity *Instance( edict_t *pent )
	{
		if( !pent )
			pent = ENT( 0 );
		CBaseEntity *pEnt = (CBaseEntity *)GET_PRIVATE( pent ); 
		return pEnt; 
	}

	static CBaseEntity *Instance( entvars_t *pev ) {
		if ( !pev )
			return Instance(ENT( 0 ));
		return Instance( ENT( pev ) );
	}
	static CBaseEntity *Instance( int eoffset) { return Instance( ENT( eoffset) ); }

	static CBaseEntity* OwnInstance(edict_t* pent)
	{
		if (FNullEnt(pent))
			return nullptr;
		return (CBaseEntity *)GET_PRIVATE(pent);
	}

	static CBaseEntity* OwnInstance(entvars_t* pev)
	{
		if (FNullEnt(pev))
			return nullptr;
		return OwnInstance(ENT(pev));
	}

	CBaseMonster *GetMonsterPointer( entvars_t *pevMonster ) 
	{ 
		CBaseEntity *pEntity = Instance( pevMonster );
		if( pEntity )
			return pEntity->MyMonsterPointer();
		return NULL;
	}
	CBaseMonster *GetMonsterPointer( edict_t *pentMonster ) 
	{ 
		CBaseEntity *pEntity = Instance( pentMonster );
		if( pEntity )
			return pEntity->MyMonsterPointer();
		return NULL;
	}

	// Ugly code to lookup all functions to make sure they are exported when set.
#if _DEBUG
	void FunctionCheck( void *pFunction, char *name ) 
	{ 
		if( pFunction && !NAME_FOR_FUNCTION( pFunction ) )
			ALERT( at_error, "No EXPORT: %s:%s (%08lx)\n", STRING( pev->classname ), name, (size_t)pFunction );
	}

	BASEPTR	ThinkSet( BASEPTR func, char *name ) 
	{ 
		m_pfnThink = func; 
		FunctionCheck( (void *)*( (int *)( (char *)this + ( offsetof( CBaseEntity, m_pfnThink ) ) ) ), name ); 
		return func;
	}
	ENTITYFUNCPTR TouchSet( ENTITYFUNCPTR func, char *name ) 
	{
		m_pfnTouch = func; 
		FunctionCheck( (void *)*( (int *)( (char *)this + ( offsetof( CBaseEntity, m_pfnTouch ) ) ) ), name );
		return func;
	}
	USEPTR UseSet( USEPTR func, char *name ) 
	{ 
		m_pfnUse = func; 
		FunctionCheck( (void *)*( (int *)( (char *)this + ( offsetof( CBaseEntity, m_pfnUse ) ) ) ), name );
		return func;
	}
	ENTITYFUNCPTR BlockedSet( ENTITYFUNCPTR func, char *name ) 
	{ 
		m_pfnBlocked = func; 
		FunctionCheck( (void *)*( (int *)( (char *)this + ( offsetof( CBaseEntity, m_pfnBlocked ) ) ) ), name ); 
		return func;
	}
#endif

	static CBaseEntity *Create( const char *szName, const Vector &vecOrigin, const Vector &vecAngles, edict_t *pentOwner = NULL, EntityOverrides entityOverrides = EntityOverrides() );
	static CBaseEntity *CreateNoSpawn( const char *szName, const Vector &vecOrigin, const Vector &vecAngles, edict_t *pentOwner = NULL, EntityOverrides entityOverrides = EntityOverrides() );
	static CBaseEntity *CreateProjectile(const ProjectileParameters& params);
	static CBaseEntity *CreateAndLaunchAsProjectile(const ProjectileParameters& params);

	virtual bool FBecomeProne() {return false;}
	edict_t *edict() { return ENT( pev ); };
	EOFFSET eoffset() { return OFFSET( pev ); };
	int entindex() { return ENTINDEX( edict() ); };

	virtual Vector Center() { return ( pev->absmax + pev->absmin ) * 0.5; }; // center point of entity
	virtual Vector EyePosition() { return pev->origin + pev->view_ofs; };			// position of eyes
	virtual Vector EarPosition() { return pev->origin + pev->view_ofs; };			// position of ears
	virtual Vector BodyTarget( const Vector &posSrc ) { return Center(); };		// position to shoot at

	virtual int Illumination() { return GETENTITYILLUM( ENT( pev ) ); };

	virtual Vector LookerEyeOrigin() { return EyePosition(); }
	virtual	bool FVisible( CBaseEntity *pEntity, CBaseEntity** ppSightBlocker = nullptr );
	virtual	bool FVisible( const Vector &vecOrigin, CBaseEntity** ppSightBlocker = nullptr );

	virtual void AddFloatPoints( float score, bool bAllowNegativeScore ) {}

	virtual const char* DefaultModel() { return nullptr; }
	virtual float DefaultHealth() { return 0.0f; }
	virtual const char* DefaultDisplayName() { return nullptr; }
	const char* DisplayName();
	virtual bool MustDisplayHUDInfo() const { return false; }

	virtual Vector DefaultMinHullSize() { return Vector{}; }
	virtual Vector DefaultMaxHullSize() { return Vector{}; }
	virtual Vector CustomMinHullSize() { return Vector{}; }
	virtual Vector CustomMaxHullSize() { return Vector{}; }
	void SetMySize(const Vector& vecMin, const Vector& vecMax);
	void SetMySize();

	virtual int DefaultSizeForGrapple() { return GRAPPLE_NOT_A_TARGET; }
	virtual int SizeForGrapple() { return DefaultSizeForGrapple(); }
	virtual bool IsDisplaceable() { return false; }
	virtual CBasePlayerWeapon* MyWeaponPointer() {return NULL;}
	virtual CBasePlayerAmmo* MyAmmoPointer() {return NULL;}

	virtual bool IsAlienMonster() { return false; }
	virtual bool HasFlesh() { return DefaultClassify() != CLASS_NONE && DefaultClassify() != CLASS_MACHINE; }
	virtual char DefaultRedefinedMaterial() { return 0; }
	virtual float InputByMonster(CBaseMonster* pMonster) { return 0.0f; }
	virtual NODE_LINKENT HandleLinkEnt(int afCapMask, bool nodeQueryStatic) { return NLE_PROHIBIT; }
	virtual bool IsDestroyableObstacle() { return false; }

	virtual void SendMessages(CBaseEntity* pClient) {}
	virtual bool HandleDoorBlockage(CBaseEntity* pDoor) { return false; }

	virtual void BeforeApplyDamageToHealth(float flDamage) {}
	bool ApplyDamageToHealth(const DamageInfo& damageInfo, entvars_t *pevAttacker, TakeDamageResult& result);
	virtual PainSoundRule DefaultPainSoundRule() { return PainSoundRule{}; }
	virtual void PainSound() {}
	void PainReaction(const DamageInfo& damageInfo);

	virtual bool CanShowObjectHint() { return true; }
	virtual bool IsUsefulToDisplayHint(CBaseEntity* pPlayer) { return true; }
	virtual bool IsLockedByMaster() { return false; }
	virtual bool PlaysItsOwnHitSounds() const { return false; }
	virtual bool MustAddToFullPack(unsigned char *pSet) { return false; }
	virtual bool IsCorpse() { return pev->deadflag == DEAD_DEAD; }
	virtual bool IsTinyCreature() { return false; }

	virtual DamageInfo GetDefaultProjectileDirectDamageInfo() { return DamageInfo{}; }
	virtual RadiusDamageInfo GetDefaultProjectileRadiusDamageInfo() { return RadiusDamageInfo{}; }
	virtual RadiusDamageInfo GetDefaultProjectileAuraRadiusDamageInfo() { return RadiusDamageInfo{}; }
	virtual bool IsRadiusDamageProjectile() { return false; }
	DamageInfo GetProjectileDirectDamageInfo();
	RadiusDamageInfo GetProjectileRadiusDamageInfo();
	RadiusDamageInfo GetProjectileAuraRadiusDamageInfo();
	void SetProjectileParamsBeforeSpawnImpl(const ProjectileParameters& params) {
		if (params.damageOverride > 0.0f)
			pev->dmg = params.damageOverride;
	}
	virtual void SetProjectileParamsBeforeSpawn(const ProjectileParameters& params) {}
	void LaunchAsProjectileImpl(float defaultSpeed, const ProjectileParameters& params) {
		float speed = params.speedOverride ? params.speedOverride : defaultSpeed;
		pev->velocity = params.direction * speed;
	}
	virtual void LaunchAsProjectile(const ProjectileParameters& params) {}
	virtual void PrepareAsAmmoEnt(int amount) {}
	virtual void DropAsAmmoEnt(int amount) {}
	void SetMyProjectileEffectFlags(int defaultEffects = 0);
	void SendProjectileTracer(CBaseEntity* pClient = nullptr);

	FloatRange GetSkillValueRange(const char* name);
	float GetSkillValue(const char* name);
	FloatRange GetSkillValueRange(const SkillBasedValue& skillValue);
	float GetSkillValue(const SkillBasedValue& skillValue);
	float GetSkillValueSupply(const SkillBasedValue& skillValue);
	void ApplyDamageInfoPatch(DamageInfo& curDamageInfo, const DamageInfoPatch& damageInfo);
	void ApplyRadiusDamageInfoPatch(RadiusDamageInfo& curRadiusDamageInfo, const RadiusDamageInfoPatch& radiusDamageInfo);
	void ApplyPunchAngle(const Vector& punchAngle);
	bool IsKnockableByTraceHullAttack(bool attackerInScriptedSequence);
	bool SetTraceHullAttackParamsFromTemplate(int eventIndex, TraceHullAttackParams& params);
	TakeDamageResult ImitateTraceHullAttack(CBaseEntity* pHurt, const TraceHullAttackParams& params, const Vector forward, const Vector right, const Vector up);

	void InsertAISound(int iType, const Vector &vecOrigin, int iVolume, float flDuration);
	void InsertAISound(int iType, int iVolume, float flDuration);
	void InsertExtraCombatSound(optional<int> assignedVolume, int defaultVolume = 384);
	void InsertExtraCombatSound();

	void MarkAsNonBlockerForPlayer();

	void InitLootRandomSeed();
	float SharedLootRandomFloat(float low, float high);
	void DropLoot(bool gibbed);

	bool CustomEquipmentDropIsEmpty();
	bool DropEquipment(const Vector& gunPos, const Vector& angles, bool extraVelocity);
	void PrecacheEquipmentDrop();

	int m_lootRandomSeed;

	RegenResult HandlePassiveRegeneration();
	bool HasResourceForActiveRegeneration();
	RegenResult HandleActiveRegeneration();

	float m_lastHurtTime;
	float m_passiveRegenTime;
	float m_activeRegenTime;
	float m_nextActiveRegen;
	float m_regenResource;
	CBaseEntity* m_passiveRegenSprite;
	CBaseEntity* m_activeRegenSprite;

	virtual float GetNativeResourceAmount() { return 0.0f; }
	virtual void SpendNativeResource(float amount) {}

	optional<int> GetClipSizeForWeapon(int weaponBit);
	bool UpdateClipSizeForWeapon(int& clipSize, int weaponBit);
	bool UpdateClipSizeForWeapon(int& clipSize);

	bool m_hasPowerShield;
	float m_shieldLastHurtTime;
	float m_shieldRegenTime;
	float m_shieldRegenResource;
	const Visual* m_shieldVisual;
	const Visual* m_shieldDebrisVisual;

	virtual FloatRange DefaultPowerShieldStrength() {
		return 0.0f;
	}
	virtual FloatRange DefaultPowerShieldRegenResourceAmount() {
		return 0.0f;
	}
	virtual const NamedVisual& PowerShieldVisual();

	float MaximumPowerShield();
	float PowerShieldAbsorption();
	void RenderPowerShield();
	void RemovePowerShield();

	void HandlePowerShieldRecharge();

	void GlowShellOn(const Visual* visual);
	void GlowShellOff();
	void GlowShellUpdate();

	void CheckDetonationOnTouch(bool& shouldDetonate, CBaseEntity* pOther);

	float m_glowShellTime;
	bool m_glowShellUpdate;

	Vector m_prevRenderColor;
	short m_prevRenderFx;
	short m_prevRenderMode;
	int m_prevRenderAmt;

	float m_flTouchedByJumpPad;
	float m_flNextPainTime;

	Vector ChildOffsetOrigin; //offset between child and parent origins
	Vector ChildOffsetAngles; //offset between child and parent angles
	Vector ChildOldAngles; //old child angles
	Vector pParentAngles;	//temp container for save parent angles
	Vector pParentOrigin;	//temp container for save parent origin
	EHANDLE m_ParentHandle;
	string_t m_ParentName;
	void SetParent(string_t newParent);
	void SetParent() { SetParent(m_ParentName); }
	void ProcessChild();
};

// Ugly technique to override base member functions
// Normally it's illegal to cast a pointer to a member function of a derived class to a pointer to a 
// member function of a base class.  static_cast is a sleezy way around that problem.

#if _DEBUG

#define SetThink( a ) ThinkSet( static_cast <void (CBaseEntity::*)(void)> (a), #a )
#define SetTouch( a ) TouchSet( static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a), #a )
#define SetUse( a ) UseSet( static_cast <void (CBaseEntity::*)(	CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )> (a), #a )
#define SetBlocked( a ) BlockedSet( static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a), #a )
#define ResetThink() SetThink(NULL)

#else

#define SetThink( a ) m_pfnThink = static_cast <void (CBaseEntity::*)(void)> (a)
#define SetTouch( a ) m_pfnTouch = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a)
#define SetUse( a ) m_pfnUse = static_cast <void (CBaseEntity::*)( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )> (a)
#define SetBlocked( a ) m_pfnBlocked = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (a)
#define ResetThink() m_pfnThink = static_cast <void (CBaseEntity::*)(void)> (NULL)
#define ResetTouch() m_pfnTouch = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (NULL)
#define ResetUse() m_pfnUse = static_cast <void (CBaseEntity::*)( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )> (NULL)
#define ResetBlocked() m_pfnBlocked = static_cast <void (CBaseEntity::*)(CBaseEntity *)> (NULL)

#endif

class CPointEntity : public CBaseEntity
{
public:
	void Spawn() override;
	int ObjectCaps() override { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

typedef struct locksounds			// sounds that doors and buttons make when locked/unlocked
{
	string_t	sLockedSound;		// sound a door makes when it's locked
	string_t	sLockedSentence;	// sentence group played when door is locked
	string_t	sUnlockedSound;		// sound a door makes when it's unlocked
	string_t	sUnlockedSentence;	// sentence group played when door is unlocked

	int		iLockedSentence;		// which sentence in sentence group to play next
	int		iUnlockedSentence;		// which sentence in sentence group to play next

	float	flwaitSound;			// time delay between playing consecutive 'locked/unlocked' sounds
	float	flwaitSentence;			// time delay between playing consecutive sentences
	BYTE	bEOFLocked;				// true if hit end of list of locked sentences
	BYTE	bEOFUnlocked;			// true if hit end of list of unlocked sentences
} locksound_t;

void PlayLockSounds( entvars_t *pev, locksound_t *pls, bool flocked, bool fbutton );

//
// generic Delay entity.
//
class CBaseDelay : public CBaseEntity
{
public:
	float m_flDelay;
	string_t m_iszKillTarget;
	EHANDLE m_hActivator;

	void KeyValue( KeyValueData *pkvd ) override;
	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];
	// common member functions
	void SUB_UseTargets( CBaseEntity *pActivator, USE_TYPE useType = USE_TOGGLE, float value = 0.0f );
	static void DelayedUse(float delay, CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, string_t target, string_t killTarget = iStringNull, float value = 0.0f );
	void EXPORT DelayThink();
};

class CBaseAnimating : public CBaseDelay
{
public:
	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	CBaseAnimating *MyAnimatingPointer() override { return this; }

	// Basic Monster Animation functions
	float StudioFrameAdvance( float flInterval = 0.0 ); // accumulate animation frame time from last time called until now
	int GetSequenceFlags();
	virtual int LookupActivity( int activity );
	virtual int LookupRegenerationActivity() { return LookupActivity(ACT_IDLE); }
	virtual int LookupJumpActivity() { return LookupActivity(ACT_IDLE); }
	int LookupActivityHeaviest( int activity );
	int LookupSequence( const char *label );
	const char *GetSequenceName( int iSequence );
	void ResetSequenceInfo();
	void DispatchAnimEvents( float flFutureInterval = 0.1 ); // Handle events that have happend since last time called up until X seconds into the future
	virtual void HandleAnimEvent( MonsterEvent_t *pEvent ) { return; }
	float SetBoneController( int iController, float flValue );
	void InitBoneControllers();
	float SetBlending( int iBlender, float flValue );
	void GetBonePosition( int iBone, Vector &origin, Vector &angles );
	int FindTransition( int iEndingSequence, int iGoalSequence, int *piDir );
	void GetAttachment( int iAttachment, Vector &origin, Vector &angles );
	void SetBodygroup( int iGroup, int iValue );
	int GetBodygroup( int iGroup );
	int ExtractBbox( int sequence, float *mins, float *maxs );
	void SetSequenceBox();
	bool SetSequenceSafeBox(float minHalfSide, float forcedHalfSide = 0.0f);
	bool HandleBaseAnimEvent(MonsterEvent_t *pEvent);

	// animation needs
	float m_flFrameRate;		// computed FPS for current sequence
	float m_flGroundSpeed;	// computed linear movement rate for current sequence
	float m_flLastEventCheck;	// last time the event list was checked
	bool m_fSequenceFinished;// flag set when StudioAdvanceFrame moves across a frame boundry
	bool m_fSequenceLoops;	// true if the sequence loops
	int m_minAnimEventFrame;
};

//
// generic Toggle entity.
//

class CBaseToggle : public CBaseAnimating
{
public:
	void				KeyValue( KeyValueData *pkvd ) override;

	TOGGLE_STATE		m_toggle_state;
	float				m_flActivateFinished;//like attack_finished, but for doors
	float				m_flMoveDistance;// how far a door should slide or rotate
	float				m_flWait;
	float				m_flLip;
	float				m_flTWidth;// for plats
	float				m_flTLength;// for plats

	Vector				m_vecPosition1;
	Vector				m_vecPosition2;
	Vector				m_vecAngle1;
	Vector				m_vecAngle2;

	float				m_flHeight;
	void (CBaseToggle::*m_pfnCallWhenMoveDone)(void);
	Vector				m_vecFinalDest;
	Vector				m_vecFinalAngle;

	int					m_bitsDamageInflict;	// DMG_ damage type that the door or tigger does

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;

	static	TYPEDESCRIPTION m_SaveData[];

	CBaseToggle *MyTogglePointer() override { return this; }
	int		GetToggleState() override { return m_toggle_state; }
	float	GetDelay() override { return m_flWait; }

	virtual bool PlaySentence( const char *pszSentence, float duration, float volume, float attenuation, bool subtitle );
	virtual void PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, bool bConcurrent, CBaseEntity *pListener );
	virtual void SentenceStop();
	virtual bool IsAllowedToSpeak() { return false; }

	// common member functions
	void LinearMove( Vector	vecDest, float flSpeed );
	void EXPORT LinearMoveDone();
	void AngularMove( Vector vecDestAngle, float flSpeed );
	void EXPORT AngularMoveDone();
	bool IsLockedByMaster() override;

	static float		AxisValue( int flags, const Vector &angles );
	static void			AxisDir( entvars_t *pev );
	static float		AxisDelta( int flags, const Vector &angle1, const Vector &angle2 );

	string_t m_sMaster;		// If this button has a master switch, this is the targetname.
							// A master switch must be of the multisource type. If all 
							// of the switches in the multisource have been triggered, then
							// the button will be allowed to operate. Otherwise, it will be
							// deactivated.
};
#define SetMoveDone( a ) m_pfnCallWhenMoveDone = static_cast <void (CBaseToggle::*)(void)> (a)



// people gib if their health is <= this at the time of death
#define	GIB_HEALTH_VALUE	-30

#define	ROUTE_SIZE			8 // how many waypoints a monster can store at one time
#define MAX_OLD_ENEMIES		4 // how many old enemies to remember

#define	bits_CAP_DUCK			( 1 << 0 )// crouch
#define	bits_CAP_JUMP			( 1 << 1 )// jump/leap
#define bits_CAP_STRAFE			( 1 << 2 )// strafe ( walk/run sideways)
#define bits_CAP_SQUAD			( 1 << 3 )// can form squads
#define	bits_CAP_SWIM			( 1 << 4 )// proficiently navigate in water
#define bits_CAP_CLIMB			( 1 << 5 )// climb ladders/ropes
#define bits_CAP_USE			( 1 << 6 )// open doors/push buttons/pull levers
#define bits_CAP_HEAR			( 1 << 7 )// can hear forced sounds
#define bits_CAP_AUTO_DOORS		( 1 << 8 )// can trigger auto doors
#define bits_CAP_OPEN_DOORS		( 1 << 9 )// can open manual doors
#define bits_CAP_TURN_HEAD		( 1 << 10)// can turn head, always bone controller 0

#define bits_CAP_RANGE_ATTACK1	( 1 << 11)// can do a range attack 1
#define bits_CAP_RANGE_ATTACK2	( 1 << 12)// can do a range attack 2
#define bits_CAP_MELEE_ATTACK1	( 1 << 13)// can do a melee attack 1
#define bits_CAP_MELEE_ATTACK2	( 1 << 14)// can do a melee attack 2

#define bits_CAP_FLY			( 1 << 15)// can fly, move all around

//#define bits_CAP_USABLE			( 1 << 16 ) // can be used by player

#define bits_CAP_DOORS_GROUP    (bits_CAP_USE | bits_CAP_AUTO_DOORS | bits_CAP_OPEN_DOORS)

#define bits_CAP_SQUAD_DENY		( 1 << 17 )
#define bits_CAP_SQUAD_ALLOW_OTHER_CLASSIFY	( 1 << 18 )
#define bits_CAP_SQUAD_SAME_CLASSNAME	( 1 << 19 )
#define bits_CAP_SQUAD_SAME_TEMPLATE	( 1 << 20 )

#define bits_CAP_MONSTERCLIPPED ( 1 << 31 )

// used by suit voice to indicate damage sustained and repaired type to player

#include "dmg_types.h"
#define DMG_TIMEBASED		(DMG_PARALYZE|DMG_NERVEGAS|DMG_POISON|DMG_RADIATION|DMG_DROWNRECOVER|DMG_ACID|DMG_SLOWBURN|DMG_SLOWFREEZE)	// mask for time-based damage

// these are the damage types that are allowed to gib corpses
#define DMG_GIB_CORPSE		( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB )

// these are the damage types that have client hud art
#define DMG_SHOWNHUD		(DMG_POISON | DMG_ACID | DMG_FREEZE | DMG_SLOWFREEZE | DMG_DROWN | DMG_BURN | DMG_SLOWBURN | DMG_NERVEGAS | DMG_RADIATION | DMG_SHOCK)

#define	itbd_Paralyze		0
#define	itbd_NerveGas		1
#define	itbd_Poison			2
#define	itbd_Radiation		3
#define	itbd_DrownRecover	4
#define	itbd_Acid			5
#define	itbd_SlowBurn		6
#define	itbd_SlowFreeze		7
#define CDMG_TIMEBASED		8

class CBaseMonster;
class CCineMonster;
class CSound;

#include "basemonster.h"

const char *ButtonSound( int sound );				// get string of button sound number
CBaseEntity* GetExtraSpeakerForEntity(CBaseEntity* pTargetEntity);

struct ApplyTakeDamageModifierResult
{
	float originalDamage;
	float modifiedDamage;
	bool wentUnderMinThreshold = false;
};

bool CheckTakeDamageConditions(const EntTemplate::DamageConditions& conditions, entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& damageInfo, CBaseEntity* pInitiator);
ApplyTakeDamageModifierResult ApplyTakeDamageModifier(const EntTemplate::DamageInfoModifier& modifier, DamageInfo& damageInfo, CBaseEntity* pTarget);

//
// Converts a entvars_t * to a class pointer
// It will allocate the class and entity if necessary
//
template <class T> T * GetClassPtr( T *a )
{
	entvars_t *pev = (entvars_t *)a;

	// allocate entity if necessary
	if( pev == NULL )
		pev = VARS( CREATE_ENTITY() );

	// get the private data
	a = (T *)GET_PRIVATE( ENT( pev ) );

	if( a == NULL ) 
	{
		// allocate private data 
		a = new( pev ) T;
		a->pev = pev;
	}
	return a;
}

// this moved here from world.cpp, to allow classes to be derived from it
//=======================
// CWorld
//
// This spawns first when each level begins.
//=======================
#define SF_WORLD_DARK		0x0001		// Fade from black at startup
#define SF_WORLD_TITLE		0x0002		// Display game title at startup
#define SF_WORLD_FORCETEAM	0x0004		// Force teams
#define SF_WORLD_FREEROAM	0x0008		// Monsters freeroaming by default

class CWorld : public CBaseEntity
{
public:
	void Spawn() override;
	void Precache() override;
	void KeyValue( KeyValueData *pkvd ) override;
};

namespace detail
{
template<typename T, FIELDTYPE ft>
struct assert_false : public std::false_type {};

template<typename T, size_t N>
struct array_error_tag : public std::false_type {};
}

template<typename T, FIELDTYPE ft, typename E = void>
struct FieldDefiner {
	static_assert(detail::assert_false<T, ft>::value, "Save-restore data type mismatch. Ensure the provided field type matches the actual C++ data type (including the array size in case it's an array)");
};

#define DEFINE_FIELD_DEFINER(type, ft) template<> struct FieldDefiner<type, ft> \
{\
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)\
	{\
		return {ft, name, offset, count, flags};\
	}\
};\
template<size_t N>\
struct FieldDefiner<type[N], ft>\
{\
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)\
	{\
		return {ft, name, offset, count, flags};\
	}\
}

DEFINE_FIELD_DEFINER(float, FIELD_FLOAT);
DEFINE_FIELD_DEFINER(string_t, FIELD_STRING);
DEFINE_FIELD_DEFINER(EOFFSET, FIELD_ENTITY);
DEFINE_FIELD_DEFINER(EHANDLE, FIELD_EHANDLE);
DEFINE_FIELD_DEFINER(entvars_t*, FIELD_EVARS);
DEFINE_FIELD_DEFINER(edict_t*, FIELD_EDICT);
DEFINE_FIELD_DEFINER(Vector, FIELD_VECTOR);
DEFINE_FIELD_DEFINER(Vector, FIELD_POSITION_VECTOR);
DEFINE_FIELD_DEFINER(int, FIELD_INTEGER);
DEFINE_FIELD_DEFINER(unsigned int, FIELD_INTEGER);
DEFINE_FIELD_DEFINER(decltype(CBaseEntity::m_pfnThink), FIELD_FUNCTION);
DEFINE_FIELD_DEFINER(decltype(CBaseEntity::m_pfnTouch), FIELD_FUNCTION);
DEFINE_FIELD_DEFINER(decltype(CBaseEntity::m_pfnUse), FIELD_FUNCTION);
DEFINE_FIELD_DEFINER(decltype(CBaseToggle::m_pfnCallWhenMoveDone), FIELD_FUNCTION);
DEFINE_FIELD_DEFINER(bool, FIELD_BOOLEAN);
DEFINE_FIELD_DEFINER(short, FIELD_SHORT);
DEFINE_FIELD_DEFINER(char, FIELD_CHARACTER);
DEFINE_FIELD_DEFINER(unsigned char, FIELD_CHARACTER);
DEFINE_FIELD_DEFINER(float, FIELD_TIME);
DEFINE_FIELD_DEFINER(string_t, FIELD_MODELNAME);
DEFINE_FIELD_DEFINER(string_t, FIELD_SOUNDNAME);
DEFINE_FIELD_DEFINER(std::uint64_t, FIELD_INT64);

template<typename T>
struct FieldDefiner<T*, FIELD_CLASSPTR, typename std::enable_if<
	std::is_base_of<CBaseEntity, T>::value>::type>
{
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)
	{
		return {FIELD_CLASSPTR, name, offset, count, flags};
	}
};

template<typename T, size_t N>
struct FieldDefiner<T*[N], FIELD_CLASSPTR, typename std::enable_if<
	std::is_base_of<CBaseEntity, T>::value>::type>
{
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)
	{
		return {FIELD_CLASSPTR, name, offset, count, flags};
	}
};

template<typename T>
struct FieldDefiner<T, FIELD_INTEGER, typename std::enable_if<std::is_enum<T>::value && sizeof(T) == sizeof(int)>::type>
{
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)
	{
		return {FIELD_INTEGER, name, offset, count, flags};
	}
};

template<typename T>
struct FieldDefiner<T, FIELD_CHARACTER, typename std::enable_if<
	std::is_pod<T>::value && !std::is_array<T>::value && sizeof(T) >= 2>::type>
{
	static TYPEDESCRIPTION D(const char* name, int offset, short count, short flags)
	{
		return {FIELD_CHARACTER, name, offset, count, flags};
	}
};

#define _FIELD_SAFE(T,name,fieldtype,count,flags) FieldDefiner<\
	std::conditional<\
		std::is_array<decltype(T::name)>::value && count != std::extent<decltype(T::name)>::value,\
		detail::array_error_tag<decltype(T::name), count>,\
		decltype(T::name)>::type, fieldtype>::D(#name, offsetof(T, name), count, flags)
#define DEFINE_FIELD(type,name,fieldtype)		_FIELD_SAFE(type, name, fieldtype, 1, 0)
#define DEFINE_ENTITY_FIELD(name,fieldtype)		_FIELD_SAFE(entvars_t, name, fieldtype, 1, 0 )
#define DEFINE_ENTITY_ARRAY(name, fieldtype, count) _FIELD_SAFE(entvars_t, name, fieldtype, count, 0)
#define DEFINE_ARRAY(type,name,fieldtype,count)		_FIELD_SAFE(type, name, fieldtype, count, 0)
#define DEFINE_ENTITY_GLOBAL_FIELD(name,fieldtype)	_FIELD_SAFE(entvars_t, name, fieldtype, 1, FTYPEDESC_GLOBAL )
#define DEFINE_GLOBAL_FIELD(type,name,fieldtype)		_FIELD_SAFE(type, name, fieldtype, 1, FTYPEDESC_GLOBAL )

#endif
