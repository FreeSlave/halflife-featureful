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
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "ggrenade.h"
#include "player.h"

class CAirtank : public CGrenade
{
	void Spawn() override;
	void Precache() override;
	void KeyValue(KeyValueData *pkvd) override;
	const char* DefaultModel() override { return "models/w_oxygen.mdl"; }
	Vector DefaultMinHullSize() override { return Vector(-16, -16, 0); }
	Vector DefaultMaxHullSize() override { return Vector(16, 16, 36); }
	float DefaultHealth() override { return 20; }
	const char* DefaultDisplayName() override { return "Airtank"; }
	void EXPORT TankThink();
	void EXPORT TankTouch( CBaseEntity *pOther );
	int  BloodColor() override { return DONT_BLEED; }
	KilledResult Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib ) override;
	RadiusDamageInfo GetDefaultProjectileRadiusDamageInfo() override {
		return RadiusDamageInfo(DamageInfo(50, DMG_BLAST));
	}

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;

	static	TYPEDESCRIPTION m_SaveData[];

	int m_state;
	float m_denySoundTime;

	string_t m_szTriggerOnConsume;
	string_t m_szTriggerOnRefill;

	static const NamedSoundScript supplySoundScript;
	static const NamedSoundScript denySoundScript;
	static const NamedSoundScript refillSoundScript;
};

LINK_ENTITY_TO_CLASS( item_airtank, CAirtank )

TYPEDESCRIPTION	CAirtank::m_SaveData[] =
{
	DEFINE_FIELD( CAirtank, m_state, FIELD_INTEGER ),
	DEFINE_FIELD( CAirtank, m_szTriggerOnConsume, FIELD_STRING ),
	DEFINE_FIELD( CAirtank, m_szTriggerOnRefill, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CAirtank, CGrenade )

const NamedSoundScript CAirtank::supplySoundScript = {
	CHAN_VOICE,
	{"doors/aliendoor3.wav"},
	"AirTank.Supply"
};

const NamedSoundScript CAirtank::denySoundScript = {
	CHAN_BODY,
	{"player/pl_swim2.wav"},
	"AirTank.Deny"
};

const NamedSoundScript CAirtank::refillSoundScript = {
	CHAN_ITEM,
	{},
	"AirTank.Refill"
};

void CAirtank::Spawn()
{
	Precache();
	// motor
	pev->movetype = MOVETYPE_FLY;
	pev->solid = SOLID_BBOX;

	SetMyModel();
	SetMySize();
	UTIL_SetOrigin( pev, pev->origin );

	SetTouch( &CAirtank::TankTouch );
	SetThink( &CAirtank::TankThink );

	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_YES;
	SetMyHealth();
	pev->max_health = pev->health;
	m_state = 1;

	InitLootRandomSeed();
}

void CAirtank::Precache()
{
	PrecacheBaseGrenadeSounds();
	PrecacheEntityResources();
	RegisterAndPrecacheSoundScript(supplySoundScript);
	RegisterAndPrecacheSoundScript(denySoundScript);
	RegisterAndPrecacheSoundScript(refillSoundScript);
}

void CAirtank::KeyValue(KeyValueData *pkvd)
{
	if (FStrEq(pkvd->szKeyName, "target_on_consume"))
	{
		m_szTriggerOnConsume = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "target_on_refill"))
	{
		m_szTriggerOnRefill = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
	{
		CGrenade::KeyValue(pkvd);
	}
}

KilledResult CAirtank::Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib )
{
	pev->owner = ENT( pevAttacker );

	// UNDONE: this should make a big bubble cloud, not an explosion

	ExplodeDownwards();
	return KilledResult();
}

void CAirtank::TankThink()
{
	// Fire trigger
	m_state = 1;
	SUB_UseTargets( this, USE_TOGGLE, 0 );

	if (m_szTriggerOnRefill)
		FireTargets(STRING(m_szTriggerOnRefill), this, this);

	EmitSoundScript(refillSoundScript);
}

void CAirtank::TankTouch( CBaseEntity *pOther )
{
	if( !pOther->IsPlayer() )
		return;

	if( !m_state )
	{
		// "no oxygen" sound
		if (m_denySoundTime <= gpGlobals->time)
		{
			EmitSoundScript(denySoundScript);
			m_denySoundTime = gpGlobals->time + 1.0f;
		}
		return;
	}

	bool supplied = false;

	CBasePlayer* pPlayer = (CBasePlayer*)pOther;
	auto handled = pPlayer->HandleCustomSupplyFrom(this);
	if (handled.has_value())
	{
		supplied = *handled;
	}
	else
	{
		float airTime = AIRTIME;

		const EntTemplate* entTemplate = GetMyEntTemplate();
		if (entTemplate)
		{
			const SupplyInfo& supply = entTemplate->GetSupplyInfo();
			if (supply.base.IsDefined())
			{
				airTime = GetSkillValueSupply(supply.base);
			}
		}

		const float nextAirFinished = gpGlobals->time + airTime;
		if (nextAirFinished > pOther->pev->air_finished)
		{
			// give player more seconds of air
			pOther->pev->air_finished = nextAirFinished;
			supplied = true;
		}
	}

	if (supplied)
	{
		// suit recharge sound
		EmitSoundScript(supplySoundScript);

		float refillDelay = GetSkillValue("airtank_refill_delay");
		refillDelay = Q_max(0.1f, refillDelay);
		pev->nextthink = gpGlobals->time + refillDelay;
		m_state = 0;
		SUB_UseTargets( this, USE_TOGGLE, 1 );

		if (m_szTriggerOnConsume)
			FireTargets(STRING(m_szTriggerOnConsume), pOther, this);
	}
}
