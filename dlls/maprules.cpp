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

//	-------------------------------------------
//
//	maprules.cpp
//
//	This module contains entities for implementing/changing game
//	rules dynamically within each map (.BSP)
//
//	-------------------------------------------

#include "extdll.h"
#include "eiface.h"
#include "util.h"
#include "gamerules.h"
//#include "maprules.h" //empty file
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "game.h"
#include "locus.h"
#include "custom_sound.h"

class CRuleEntity : public CBaseEntity
{
public:
	void	Spawn() override;
	void	KeyValue( KeyValueData *pkvd ) override;
	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

	void	SetMaster( string_t iszMaster ) { m_iszMaster = iszMaster; }

protected:
	bool	CanFireForActivator( CBaseEntity *pActivator );

private:
	string_t	m_iszMaster;
};

TYPEDESCRIPTION	CRuleEntity::m_SaveData[] = 
{
	DEFINE_FIELD( CRuleEntity, m_iszMaster, FIELD_STRING),
};

IMPLEMENT_SAVERESTORE( CRuleEntity, CBaseEntity )

void CRuleEntity::Spawn()
{
	pev->solid			= SOLID_NOT;
	pev->movetype		= MOVETYPE_NONE;
	pev->effects		= EF_NODRAW;
}

void CRuleEntity::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq(pkvd->szKeyName, "master" ) )
	{
		SetMaster( ALLOC_STRING( pkvd->szValue ) );
		pkvd->fHandled = true;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

bool CRuleEntity::CanFireForActivator( CBaseEntity *pActivator )
{
	if( m_iszMaster )
	{
		return UTIL_IsMasterTriggered( m_iszMaster, pActivator );
	}
	return true;
}

// 
// CRulePointEntity -- base class for all rule "point" entities (not brushes)
//
class CRulePointEntity : public CRuleEntity
{
public:
	void		Spawn() override;
};

void CRulePointEntity::Spawn()
{
	CRuleEntity::Spawn();
	pev->frame			= 0;
	pev->model			= 0;
}

// 
// CRuleBrushEntity -- base class for all rule "brush" entities (not brushes)
// Default behavior is to set up like a trigger, invisible, but keep the model for volume testing
//
class CRuleBrushEntity : public CRuleEntity
{
public:
	void		Spawn() override;
	int ObjectCaps() override { return CRuleEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

private:
};

void CRuleBrushEntity::Spawn()
{
	SET_MODEL( edict(), STRING(pev->model) );
	CRuleEntity::Spawn();
}

// CGameScore / game_score	-- award points to player / team 
//	Points +/- total
//	Flag: Allow negative scores					SF_SCORE_NEGATIVE
//	Flag: Award points to team in teamplay		SF_SCORE_TEAM

#define SF_SCORE_NEGATIVE			0x0001
#define SF_SCORE_TEAM				0x0002

class CGameScore : public CRulePointEntity
{
public:
	void	Spawn() override;
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void	KeyValue( KeyValueData *pkvd ) override;

	inline	int		Points() { return (int)pev->frags; }
	inline	bool	AllowNegativeScore() { return FBitSet(pev->spawnflags, SF_SCORE_NEGATIVE); }
	inline	bool	AwardToTeam() { return FBitSet(pev->spawnflags, SF_SCORE_TEAM); }

	inline	void	SetPoints( int points ) { pev->frags = points; }

private:
};

LINK_ENTITY_TO_CLASS( game_score, CGameScore )

void CGameScore::Spawn()
{
	CRulePointEntity::Spawn();
}

void CGameScore::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "points" ) )
	{
		SetPoints( atoi( pkvd->szValue ) );
		pkvd->fHandled = true;
	}
	else
		CRulePointEntity::KeyValue( pkvd );
}

void CGameScore::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	// Only players can use this
	if( pActivator && pActivator->IsPlayer() )
	{
		if( AwardToTeam() )
		{
			pActivator->AddPointsToTeam( Points(), AllowNegativeScore() );
		}
		else
		{
			pActivator->AddPoints( Points(), AllowNegativeScore() );
		}
	}
}

// CGameEnd / game_end	-- Ends the game in MP

class CGameEnd : public CRulePointEntity
{
public:
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
private:
};

LINK_ENTITY_TO_CLASS( game_end, CGameEnd )

void CGameEnd::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	g_pGameRules->EndMultiplayerGame();
}

//
// CGameText / game_text	-- NON-Localized HUD Message (use env_message to display a titles.txt message)
//	Flag: All players					SF_ENVTEXT_ALLPLAYERS
//

#define SF_ENVTEXT_ALLPLAYERS			0x0001
#define SF_ENVTEXT_ONLY_ONCE			0x0002

class CGameText : public CRulePointEntity
{
public:
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void	KeyValue( KeyValueData *pkvd ) override;

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

	inline	bool	MessageToAll() { return (pev->spawnflags & SF_ENVTEXT_ALLPLAYERS); }
	inline	void	MessageSet( const char *pMessage ) { pev->message = ALLOC_STRING(pMessage); }
	inline	const char *MessageGet()	{ return STRING(pev->message); }

	void EXPORT TriggerThink();
private:
	hudtextparms_t	m_textParms;
	EHANDLE m_hActivator;
};

LINK_ENTITY_TO_CLASS( game_text, CGameText )

// Save parms as a block.  Will break save/restore if the structure changes, but this entity didn't ship with Half-Life, so
// it can't impact saved Half-Life games.
TYPEDESCRIPTION	CGameText::m_SaveData[] = 
{
	DEFINE_ARRAY( CGameText, m_textParms, FIELD_CHARACTER, sizeof(hudtextparms_t) ),
	DEFINE_FIELD( CGameText, m_hActivator, FIELD_EHANDLE ),
};

IMPLEMENT_SAVERESTORE( CGameText, CRulePointEntity )

void CGameText::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "channel" ) )
	{
		m_textParms.channel = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "x" ) )
	{
		m_textParms.x = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq(pkvd->szKeyName, "y" ) )
	{
		m_textParms.y = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "effect" ) )
	{
		m_textParms.effect = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "color" ) )
	{
		int color[4];
		UTIL_StringToIntArray( color, 4, pkvd->szValue );
		m_textParms.r1 = color[0];
		m_textParms.g1 = color[1];
		m_textParms.b1 = color[2];
		m_textParms.a1 = color[3];
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "color2" ) )
	{
		int color[4];
		UTIL_StringToIntArray( color, 4, pkvd->szValue );
		m_textParms.r2 = color[0];
		m_textParms.g2 = color[1];
		m_textParms.b2 = color[2];
		m_textParms.a2 = color[3];
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "fadein" ) )
	{
		m_textParms.fadeinTime = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "fadeout" ) )
	{
		m_textParms.fadeoutTime = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "holdtime" ) )
	{
		m_textParms.holdTime = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq(pkvd->szKeyName, "fxtime" ) )
	{
		m_textParms.fxTime = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else
		CRulePointEntity::KeyValue( pkvd );
}

void CGameText::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	if( MessageToAll() )
	{
		UTIL_HudMessageAll( m_textParms, MessageGet() );
	}
	else
	{
		CBasePlayer* pPlayer = g_pGameRules->EffectivePlayer(pActivator);
		if( pPlayer && pPlayer->IsNetClient() )
		{
			UTIL_HudMessage( pPlayer, m_textParms, MessageGet() );
		}
	}

	if (pev->target)
	{
		m_hActivator = pActivator;
		SetThink(&CGameText::TriggerThink);
		pev->nextthink = gpGlobals->time + m_textParms.fadeinTime + m_textParms.holdTime + m_textParms.fadeoutTime;
	}
	else if (pev->spawnflags & SF_ENVTEXT_ONLY_ONCE)
	{
		SetThink(&CGameText::SUB_Remove);
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

//LRC
void CGameText::TriggerThink()
{
	SUB_UseTargets(m_hActivator, USE_TOGGLE);

	if (pev->spawnflags & SF_ENVTEXT_ONLY_ONCE)
	{
		SetThink(&CGameText::SUB_Remove);
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

#define SF_GAMESOUND_ALLPLAYERS		0x0001
#define SF_GAMESOUND_ONLY_ONCE		0x0002

#define GAMESOUND_WAIT_TIME			2.0f

class CGameSound : public CPointEntity
{
public:
	void Spawn() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	void EXPORT WaitThink();

private:
	bool Send( CBaseEntity *pActivator, bool stop );
	void Finish();

	EHANDLE m_hActivator;
	float m_flWaitUntil;
};

LINK_ENTITY_TO_CLASS( game_sound, CGameSound )

TYPEDESCRIPTION CGameSound::m_SaveData[] =
{
	DEFINE_FIELD( CGameSound, m_hActivator, FIELD_EHANDLE ),
	DEFINE_FIELD( CGameSound, m_flWaitUntil, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CGameSound, CPointEntity )

void CGameSound::Spawn()
{
	CPointEntity::Spawn();
	if (pev->health <= 0)
		pev->health = 10;
}

void CGameSound::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq( pkvd->szKeyName, "volume" ))
	{
		pev->health = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else
		CPointEntity::KeyValue( pkvd );
}

bool CGameSound::Send( CBaseEntity *pActivator, bool stop )
{
	const float volume = pev->health * 0.1f;
	bool sent = false;

	CBasePlayer *pSingle = nullptr;
	if (!FBitSet( pev->spawnflags, SF_GAMESOUND_ALLPLAYERS ))
		pSingle = g_pGameRules->EffectivePlayer( pActivator );

	for (int i = 1; i <= gpGlobals->maxClients; ++i)
	{
		CBasePlayer *pPlayer = static_cast<CBasePlayer*>(UTIL_PlayerByIndex(i));
		if (!pPlayer || !g_PlayerFullyInitialized[i - 1] || !pPlayer->IsNetClient())
			continue;
		if (!FBitSet( pev->spawnflags, SF_GAMESOUND_ALLPLAYERS ) && pPlayer != pSingle)
			continue;

		SendGameSound( pPlayer->edict(), STRING( pev->message ), volume, stop );
		sent = true;
	}
	return sent;
}

void CGameSound::Finish()
{
	SetThink( nullptr );
	if( FBitSet( pev->spawnflags, SF_GAMESOUND_ONLY_ONCE ) )
		UTIL_Remove( this );
}

void CGameSound::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (FStringNull( pev->message ) )
		return;

	if (useType == USE_OFF)
	{
		SetThink( nullptr );
		Send(pActivator, true);
		return;
	}

	if (Send(pActivator, false))
	{
		Finish();
	}
	else
	{
		// wait for player initialization, just in case
		m_hActivator = pActivator;
		m_flWaitUntil = gpGlobals->time + GAMESOUND_WAIT_TIME;
		SetThink( &CGameSound::WaitThink );
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

void CGameSound::WaitThink()
{
	if (Send(m_hActivator, false) || gpGlobals->time >= m_flWaitUntil)
		Finish();
	else
		pev->nextthink = gpGlobals->time + 0.1f;
}

//
// CGameTeamMaster / game_team_master	-- "Masters" like multisource, but based on the team of the activator
// Only allows mastered entity to fire if the team matches my team
//
// team index (pulled from server team list "mp_teamlist"
// Flag: Remove on Fire
// Flag: Any team until set?		-- Any team can use this until the team is set (otherwise no teams can use it)
//

#define SF_TEAMMASTER_FIREONCE			0x0001
#define SF_TEAMMASTER_ANYTEAM			0x0002

class CGameTeamMaster : public CRulePointEntity
{
public:
	void		KeyValue( KeyValueData *pkvd ) override;
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	int			ObjectCaps() override { return CRulePointEntity:: ObjectCaps() | FCAP_MASTER; }

	bool		IsTriggered( CBaseEntity *pActivator ) override;
	const char	*TeamID() override;
	inline bool RemoveOnFire() { return FBitSet(pev->spawnflags, SF_TEAMMASTER_FIREONCE); }
	inline bool AnyTeam() { return FBitSet(pev->spawnflags, SF_TEAMMASTER_ANYTEAM); }

private:
	bool		TeamMatch( CBaseEntity *pActivator );

	int			m_teamIndex;
	USE_TYPE	triggerType;
};

LINK_ENTITY_TO_CLASS( game_team_master, CGameTeamMaster )

void CGameTeamMaster::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "teamindex" ) )
	{
		m_teamIndex = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "triggerstate" ) )
	{
		int type = atoi( pkvd->szValue );
		switch( type )
		{
		case 0:
			triggerType = USE_OFF;
			break;
		case 2:
			triggerType = USE_TOGGLE;
			break;
		default:
			triggerType = USE_ON;
			break;
		}
		pkvd->fHandled = true;
	}
	else
		CRulePointEntity::KeyValue( pkvd );
}

void CGameTeamMaster::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	if( useType == USE_SET )
	{
		if( value < 0 )
		{
			m_teamIndex = -1;
		}
		else
		{
			m_teamIndex = g_pGameRules->GetTeamIndex( pActivator->TeamID() );
		}
		return;
	}

	if( TeamMatch( pActivator ) )
	{
		SUB_UseTargets( pActivator, triggerType, value );
		if( RemoveOnFire() )
			UTIL_Remove( this );
	}
}

bool CGameTeamMaster::IsTriggered( CBaseEntity *pActivator )
{
	return TeamMatch( pActivator );
}

const char *CGameTeamMaster::TeamID()
{
	if( m_teamIndex < 0 )		// Currently set to "no team"
		return "";

	return g_pGameRules->GetIndexedTeamName( m_teamIndex );		// UNDONE: Fill this in with the team from the "teamlist"
}

bool CGameTeamMaster::TeamMatch( CBaseEntity *pActivator )
{
	if( m_teamIndex < 0 && AnyTeam() )
		return true;

	if( !pActivator )
		return false;

	return UTIL_TeamsMatch( pActivator->TeamID(), TeamID() );
}

//
// CGameTeamSet / game_team_set	-- Changes the team of the entity it targets to the activator's team
// Flag: Fire once
// Flag: Clear team				-- Sets the team to "NONE" instead of activator

#define SF_TEAMSET_FIREONCE			0x0001
#define SF_TEAMSET_CLEARTEAM		0x0002

class CGameTeamSet : public CRulePointEntity
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	inline bool RemoveOnFire() { return FBitSet(pev->spawnflags, SF_TEAMSET_FIREONCE); }
	inline bool ShouldClearTeam() { return FBitSet(pev->spawnflags, SF_TEAMSET_CLEARTEAM); }

private:
};

LINK_ENTITY_TO_CLASS( game_team_set, CGameTeamSet )

void CGameTeamSet::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	if( ShouldClearTeam() )
	{
		SUB_UseTargets( pActivator, USE_SET, -1 );
	}
	else
	{
		SUB_UseTargets( pActivator, USE_SET, 0 );
	}

	if( RemoveOnFire() )
	{
		UTIL_Remove( this );
	}
}

//
// CGamePlayerZone / game_player_zone -- players in the zone fire my target when I'm fired
//
// Needs master?
class CGamePlayerZone : public CRuleBrushEntity
{
public:
	void		KeyValue( KeyValueData *pkvd ) override;
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

private:
	string_t	m_iszInTarget;
	string_t	m_iszOutTarget;
	string_t	m_iszInCount;
	string_t	m_iszOutCount;
};

LINK_ENTITY_TO_CLASS( game_zone_player, CGamePlayerZone )
TYPEDESCRIPTION	CGamePlayerZone::m_SaveData[] =
{
	DEFINE_FIELD( CGamePlayerZone, m_iszInTarget, FIELD_STRING ),
	DEFINE_FIELD( CGamePlayerZone, m_iszOutTarget, FIELD_STRING ),
	DEFINE_FIELD( CGamePlayerZone, m_iszInCount, FIELD_STRING ),
	DEFINE_FIELD( CGamePlayerZone, m_iszOutCount, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CGamePlayerZone, CRuleBrushEntity )

void CGamePlayerZone::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq(pkvd->szKeyName, "intarget" ) )
	{
		m_iszInTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "outtarget" ) )
	{
		m_iszOutTarget = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "incount" ) )
	{
		m_iszInCount = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "outcount" ) )
	{
		m_iszOutCount = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else
		CRuleBrushEntity::KeyValue( pkvd );
}

void CGamePlayerZone::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int playersInCount = 0;
	int playersOutCount = 0;

	if( !CanFireForActivator( pActivator ) )
		return;

	CBaseEntity *pPlayer = NULL;

	for( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer )
		{
			TraceResult trace;
			int			hullNumber;

			hullNumber = human_hull;
			if( pPlayer->pev->flags & FL_DUCKING )
			{
				hullNumber = head_hull;
			}

			UTIL_TraceModel( pPlayer->pev->origin, pPlayer->pev->origin, hullNumber, edict(), &trace );

			if( trace.fStartSolid )
			{
				playersInCount++;
				if( m_iszInTarget )
				{
					FireTargets( STRING( m_iszInTarget ), pPlayer, pActivator, useType, value );
				}
			}
			else
			{
				playersOutCount++;
				if( m_iszOutTarget )
				{
					FireTargets( STRING( m_iszOutTarget ), pPlayer, pActivator, useType, value );
				}
			}
		}
	}

	if( m_iszInCount )
	{
		FireTargets( STRING( m_iszInCount ), pActivator, this, USE_SET, playersInCount );
	}

	if( m_iszOutCount )
	{
		FireTargets( STRING( m_iszOutCount ), pActivator, this, USE_SET, playersOutCount );
	}
}

//
// CGamePlayerHurt / game_player_hurt	-- Damages the player who fires it
// Flag: Fire once

#define SF_PKILL_FIREONCE			0x0001

class CGamePlayerHurt : public CRulePointEntity
{
public:
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	inline bool RemoveOnFire() { return (pev->spawnflags & SF_PKILL_FIREONCE); }

private:
};

LINK_ENTITY_TO_CLASS( game_player_hurt, CGamePlayerHurt )

void CGamePlayerHurt::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	if( pActivator->IsPlayer() )
	{
		if( pev->dmg < 0 )
			pActivator->TakeHealth( this, -pev->dmg, HEAL_GENERIC );
		else
			pActivator->TakeDamage( pev, pev, DamageInfo(pev->dmg, DMG_GENERIC) );
	}

	SUB_UseTargets( pActivator, useType, value );

	if( RemoveOnFire() )
	{
		UTIL_Remove( this );
	}
}

//
// CGameCounter / game_counter	-- Counts events and fires target
// Flag: Fire once
// Flag: Reset on Fire

#define SF_GAMECOUNT_FIREONCE			0x0001
#define SF_GAMECOUNT_RESET				0x0002
#define SF_GAMECOUNT_FIREOVERLIMIT		0x0004

class CGameCounter : public CRulePointEntity
{
public:
	void		Spawn() override;
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	inline bool RemoveOnFire() { return FBitSet(pev->spawnflags, SF_GAMECOUNT_FIREONCE); }
	inline bool ResetOnFire() { return FBitSet(pev->spawnflags, SF_GAMECOUNT_RESET); }

	inline void CountUp() { pev->frags++; }
	inline void CountDown() { pev->frags--; }
	inline void ResetCount() { pev->frags = pev->dmg; }
	inline int CountValue() { return (int)pev->frags; }
	inline int LimitValue() { return (int)pev->health; }

	inline bool HitLimit() {
		const int countValue = CountValue();
		const int limitValue = LimitValue();
		if (FBitSet(pev->spawnflags, SF_GAMECOUNT_FIREOVERLIMIT))
			return countValue >= limitValue;
		else
			return countValue == limitValue;
	}

	bool CalcRatio( CBaseEntity *pLocus, float* outResult ) override;

private:

	inline void SetCountValue( int value ) { pev->frags = value; }
	inline void SetInitialValue( int value ) { pev->dmg = value; }
};

LINK_ENTITY_TO_CLASS( game_counter, CGameCounter )

void CGameCounter::Spawn()
{
	// Save off the initial count
	SetInitialValue( CountValue() );
	CRulePointEntity::Spawn();
}

void CGameCounter::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	switch( useType )
	{
	case USE_ON:
	case USE_TOGGLE:
		CountUp();
		break;
	case USE_OFF:
		CountDown();
		break;
	case USE_SET:
		SetCountValue( (int)value );
		break;
	}

	if( HitLimit() )
	{
		SUB_UseTargets( pActivator );
		if( RemoveOnFire() )
		{
			UTIL_Remove( this );
		}

		if( ResetOnFire() )
		{
			ResetCount();
		}
	}
}

bool CGameCounter::CalcRatio( CBaseEntity *pLocus, float* outResult )
{
	*outResult = pev->frags;
	return true;
}

//
// CGameCounterSet / game_counter_set	-- Sets the counter's value
// Flag: Fire once

#define SF_GAMECOUNTSET_FIREONCE			0x0001

class CGameCounterSet : public CRulePointEntity
{
public:
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	inline bool RemoveOnFire() { return (pev->spawnflags & SF_GAMECOUNTSET_FIREONCE); }

private:
};

LINK_ENTITY_TO_CLASS( game_counter_set, CGameCounterSet )

void CGameCounterSet::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	SUB_UseTargets( pActivator, USE_SET, pev->frags );

	if( RemoveOnFire() )
	{
		UTIL_Remove( this );
	}
}

//
// CGamePlayerEquip / game_playerequip	-- Sets the default player equipment
// Flag: USE Only

#define SF_PLAYEREQUIP_USEONLY			0x0001
#define MAX_EQUIP		32

class CGamePlayerEquip : public CRulePointEntity
{
public:
	void		KeyValue( KeyValueData *pkvd ) override;
	void		Touch( CBaseEntity *pOther ) override;
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	inline bool	UseOnly() { return (pev->spawnflags & SF_PLAYEREQUIP_USEONLY); }

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

private:
	void		EquipPlayer( CBaseEntity *pPlayer );

	string_t	m_weaponNames[MAX_EQUIP];
	int			m_weaponCount[MAX_EQUIP];
};

LINK_ENTITY_TO_CLASS( game_player_equip, CGamePlayerEquip )

TYPEDESCRIPTION CGamePlayerEquip::m_SaveData[] =
{
	DEFINE_ARRAY( CGamePlayerEquip, m_weaponNames, FIELD_STRING, MAX_EQUIP ),
	DEFINE_ARRAY( CGamePlayerEquip, m_weaponCount, FIELD_INTEGER, MAX_EQUIP ),
};

IMPLEMENT_SAVERESTORE( CGamePlayerEquip, CRulePointEntity )

void CGamePlayerEquip::KeyValue( KeyValueData *pkvd )
{
	CRulePointEntity::KeyValue( pkvd );

	if( !pkvd->fHandled )
	{
		for( int i = 0; i < MAX_EQUIP; i++ )
		{
			if( !m_weaponNames[i] )
			{
				char tmp[128];

				UTIL_StripToken( pkvd->szKeyName, tmp, sizeof( tmp ));

				m_weaponNames[i] = ALLOC_STRING( tmp );
				m_weaponCount[i] = atoi( pkvd->szValue );
				m_weaponCount[i] = Q_max( 1, m_weaponCount[i] );
				pkvd->fHandled = true;
				break;
			}
		}
	}
}

void CGamePlayerEquip::Touch( CBaseEntity *pOther )
{
	if( !CanFireForActivator( pOther ) )
		return;

	if( UseOnly() )
		return;

	EquipPlayer( pOther );
}

void CGamePlayerEquip::EquipPlayer( CBaseEntity *pEntity )
{
	CBasePlayer *pPlayer = NULL;

	if( pEntity->IsPlayer() )
	{
		pPlayer = (CBasePlayer *)pEntity;
	}

	if( !pPlayer )
		return;

	for( int i = 0; i < MAX_EQUIP; i++ )
	{
		if( !m_weaponNames[i] )
			break;

		if( g_pGameRules->IsBustingGame() && !strcmp( STRING( m_weaponNames[i] ), "weapon_egon" ))
			continue;

		for( int j = 0; j < m_weaponCount[i]; j++ )
		{
 			pPlayer->GiveNamedItem( STRING( m_weaponNames[i] ) );
		}
	}
}

void CGamePlayerEquip::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	EquipPlayer( pActivator );
}

//
// CGamePlayerTeam / game_player_team	-- Changes the team of the player who fired it
// Flag: Fire once
// Flag: Kill Player
// Flag: Gib Player

#define SF_PTEAM_FIREONCE			0x0001
#define SF_PTEAM_KILL    			0x0002
#define SF_PTEAM_GIB     			0x0004

class CGamePlayerTeam : public CRulePointEntity
{
public:
	void		Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

private:
	inline bool RemoveOnFire() { return FBitSet(pev->spawnflags, SF_PTEAM_FIREONCE); }
	inline bool ShouldKillPlayer() { return FBitSet(pev->spawnflags, SF_PTEAM_KILL); }
	inline bool ShouldGibPlayer() { return FBitSet(pev->spawnflags, SF_PTEAM_GIB); }
	
	const char *TargetTeamName( const char *pszTargetName );
};

LINK_ENTITY_TO_CLASS( game_player_team, CGamePlayerTeam )

const char *CGamePlayerTeam::TargetTeamName( const char *pszTargetName )
{
	CBaseEntity *pTeamEntity = NULL;

	while( ( pTeamEntity = UTIL_FindEntityByTargetname( pTeamEntity, pszTargetName ) ) != NULL )
	{
		if( FClassnameIs( pTeamEntity->pev, "game_team_master" ) )
			return pTeamEntity->TeamID();
	}

	return NULL;
}

void CGamePlayerTeam::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( !CanFireForActivator( pActivator ) )
		return;

	if( pActivator->IsPlayer() )
	{
		const char *pszTargetTeam = TargetTeamName( STRING(pev->target) );
		if ( pszTargetTeam )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)pActivator;
			g_pGameRules->ChangePlayerTeam( pPlayer, pszTargetTeam, ShouldKillPlayer(), ShouldGibPlayer() );
		}
	}
	
	if( RemoveOnFire() )
	{
		UTIL_Remove( this );
	}
}

/*
 * Starting player settings, like initial health, armor, weapons and items
 */
enum
{
	VALUE_SETTING_DEFAULT = 0,
	VALUE_SETTING_SET,
	VALUE_SETTING_ADD,
	VALUE_SETTING_SUBTRACT,
	VALUE_SETTING_ATMAX,
	VALUE_SETTING_ATLEAST
};

class CGamePlayerSettings : public CRulePointEntity
{
public:
	enum {
		SUIT_LIGHT_NOTHING = -1,
		SUIT_LIGHT_DEFAULT = 0,
		SUIT_LIGHT_FLASHLIGHT = 1,
		SUIT_LIGHT_NVG = 2,
	};

	enum
	{
		WEAPON_SETTING_REMOVE = -1,
		WEAPON_SETTING_NOCHANGE = 0,
		WEAPON_SETTING_GIVE = 1,
		WEAPON_SETTING_GIVE_ALLOW_DUP = 2,
	};

	void PreEntvarsKeyvalue( KeyValueData* pkvd ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		EquipPlayer(g_pGameRules->EffectiveAlivePlayer(pActivator));
	}
	void Touch( CBaseEntity *pOther ) override
	{
		EquipPlayer( pOther );
	}

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

private:
	void EquipPlayer( CBaseEntity *pPlayer );
	enum
	{
		SuitLongLogon,
		SuitShortLogon,
		SuitNoLogon
	};
	int m_ammoCounts[MAX_AMMO_TYPES];
	string_t m_weapons[MAX_WEAPONS];
	short m_weaponSettings[MAX_WEAPONS];
	short m_suit;
	short m_suitLogon;
	short m_suitLight;
	short m_longjump;

	bool m_allowOverheal;
	bool m_allowOvercharge;
	float m_armorStrength;

	short m_healthSetting;
	short m_armorSetting;
	short m_maxHealthSetting;
	short m_maxArmorSetting;

	int m_antidotes;
	int m_radcans;
	int m_adrenalines;

	short m_antidoteSetting;
	short m_radcanSetting;
	short m_adrenalineSetting;
};

LINK_ENTITY_TO_CLASS( game_player_settings, CGamePlayerSettings )

TYPEDESCRIPTION	CGamePlayerSettings::m_SaveData[] =
{
	DEFINE_ARRAY( CGamePlayerSettings, m_ammoCounts, FIELD_INTEGER, MAX_AMMO_TYPES ),
	DEFINE_ARRAY( CGamePlayerSettings, m_weapons, FIELD_STRING, MAX_WEAPONS ),
	DEFINE_ARRAY( CGamePlayerSettings, m_weaponSettings, FIELD_SHORT, MAX_WEAPONS ),
	DEFINE_FIELD( CGamePlayerSettings, m_suit, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_suitLogon, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_suitLight, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_longjump, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_allowOverheal, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGamePlayerSettings, m_allowOvercharge, FIELD_BOOLEAN ),
	DEFINE_FIELD( CGamePlayerSettings, m_armorStrength, FIELD_FLOAT ),
	DEFINE_FIELD( CGamePlayerSettings, m_healthSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_armorSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_maxHealthSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_maxArmorSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_antidotes, FIELD_INTEGER ),
	DEFINE_FIELD( CGamePlayerSettings, m_radcans, FIELD_INTEGER ),
	DEFINE_FIELD( CGamePlayerSettings, m_adrenalines, FIELD_INTEGER ),
	DEFINE_FIELD( CGamePlayerSettings, m_antidoteSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_radcanSetting, FIELD_SHORT ),
	DEFINE_FIELD( CGamePlayerSettings, m_adrenalineSetting, FIELD_SHORT ),
};

IMPLEMENT_SAVERESTORE( CGamePlayerSettings, CRulePointEntity )

template<typename T>
T stringToNumber(const char* str)
{
	static_assert(sizeof(T) == 0, "unsupported return type");
	return T{};
}

template<>
float stringToNumber<float>(const char* str)
{
	return atof(str);
}

template<>
int stringToNumber<int>(const char* str)
{
	return atoi(str);
}

template<typename T>
void ParseValueAndSetting(T& value, short& setting, const char* str)
{
	if (*str == '=')
	{
		setting = VALUE_SETTING_SET;
		++str;
	}
	else if (*str == '+')
	{
		setting = VALUE_SETTING_ADD;
		++str;
	}
	else if (*str == '-')
	{
		setting = VALUE_SETTING_SUBTRACT;
		++str;
	}
	else if (*str == '<')
	{
		setting = VALUE_SETTING_ATMAX;
		++str;
	}
	else if (*str == '>')
	{
		setting = VALUE_SETTING_ATLEAST;
		++str;
	}
	else
	{
		setting = VALUE_SETTING_DEFAULT;
	}
	value = stringToNumber<T>(str);
}

void CGamePlayerSettings::PreEntvarsKeyvalue( KeyValueData* pkvd )
{
	if (FStrEq(pkvd->szKeyName, "health"))
	{
		ParseValueAndSetting(pev->health, m_healthSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "max_health"))
	{
		ParseValueAndSetting(pev->max_health, m_maxHealthSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "armorvalue"))
	{
		ParseValueAndSetting(pev->armorvalue, m_armorSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
		CRulePointEntity::PreEntvarsKeyvalue(pkvd);
}

void CGamePlayerSettings::KeyValue(KeyValueData *pkvd)
{
	const char* ammoName = pkvd->szKeyName;
	if (*ammoName == '_')
		ammoName++;
	else
		ammoName = FixedAmmoName(ammoName);

	const AmmoType* ammoType = CBasePlayerWeapon::GetAmmoType(ammoName);
	if (ammoType)
	{
		m_ammoCounts[ammoType->id] = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "suit"))
	{
		m_suit = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "suitlogon"))
	{
		m_suitLogon = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "suitlight"))
	{
		m_suitLight = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "longjump"))
	{
		m_longjump = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "max_armor"))
	{
		ParseValueAndSetting(pev->armortype, m_maxArmorSetting, pkvd->szValue);
		pev->armortype = (int)pev->armortype;
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "allow_overheal"))
	{
		m_allowOverheal = atoi(pkvd->szValue) != 0;
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "allow_overcharge"))
	{
		m_allowOvercharge = atoi(pkvd->szValue) != 0;
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "antidotes"))
	{
		ParseValueAndSetting(m_antidotes, m_antidoteSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "radcans"))
	{
		ParseValueAndSetting(m_radcans, m_radcanSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "adrenalines"))
	{
		ParseValueAndSetting(m_adrenalines, m_adrenalineSetting, pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "armor_strength"))
	{
		m_armorStrength = atof(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (strncmp(pkvd->szKeyName, "weapon_", 7) == 0)
	{
		for (size_t i=0; i<ARRAYSIZE(m_weapons); ++i)
		{
			if (FStringNull(m_weapons[i]))
			{
				m_weapons[i] = ALLOC_STRING(pkvd->szKeyName);
				m_weaponSettings[i] = atoi(pkvd->szValue);
				break;
			}
			if (FStrEq(pkvd->szKeyName, STRING(m_weapons[i])))
			{
				m_weaponSettings[i] = atoi(pkvd->szValue);
				break;
			}
		}
		pkvd->fHandled = true;
	}
	else
		CRulePointEntity::KeyValue(pkvd);
}

void CGamePlayerSettings::EquipPlayer(CBaseEntity *pPlayer)
{
	if (!pPlayer || !pPlayer->IsPlayer())
		return;

	CBasePlayer* player = (CBasePlayer*)pPlayer;

	const bool clampHealthToMax = !m_allowOverheal;

	switch(m_maxHealthSetting)
	{
	case VALUE_SETTING_SET:
		player->SetMaxHealth(pev->max_health, clampHealthToMax);
		break;
	case VALUE_SETTING_ADD:
		player->SetMaxHealth(player->pev->max_health + pev->max_health, clampHealthToMax);
		break;
	case VALUE_SETTING_SUBTRACT:
		player->SetMaxHealth(player->pev->max_health - pev->max_health, clampHealthToMax);
		break;
	case VALUE_SETTING_ATMAX:
		if (player->pev->max_health > pev->max_health)
		{
			player->SetMaxHealth(pev->max_health, clampHealthToMax);
		}
		break;
	case VALUE_SETTING_ATLEAST:
		if (player->pev->max_health < pev->max_health)
		{
			player->SetMaxHealth(pev->max_health, clampHealthToMax);
		}
		break;
	default:
		if (pev->max_health > 0)
		{
			player->SetMaxHealth(pev->max_health, clampHealthToMax);
		}
		break;
	}

	const bool clampArmorToMax = !m_allowOvercharge;

	switch(m_maxArmorSetting)
	{
	case VALUE_SETTING_SET:
		player->SetMaxArmor(pev->armortype, clampArmorToMax);
		break;
	case VALUE_SETTING_ADD:
		player->SetMaxArmor(player->MaxArmor() + pev->armortype, clampArmorToMax);
		break;
	case VALUE_SETTING_SUBTRACT:
		player->SetMaxArmor(player->MaxArmor() - pev->armortype, clampArmorToMax);
		break;
	case VALUE_SETTING_ATMAX:
		if (player->MaxArmor() > pev->armortype)
		{
			player->SetMaxArmor(pev->armortype, clampArmorToMax);
		}
		break;
	case VALUE_SETTING_ATLEAST:
		if (player->MaxArmor() < pev->armortype)
		{
			player->SetMaxArmor(pev->armortype, clampArmorToMax);
		}
		break;
	default:
		if (pev->armortype > 0)
		{
			player->SetMaxArmor(pev->armortype, clampArmorToMax);
		}
		break;
	}

	switch (m_healthSetting) {
	case VALUE_SETTING_SET:
		player->SetHealth(pev->health, m_allowOverheal);
		break;
	case VALUE_SETTING_ADD:
		player->TakeHealth(this, (int)pev->health, m_allowOverheal ? HEAL_ALLOW_OVERFLOW : HEAL_GENERIC);
		break;
	case VALUE_SETTING_SUBTRACT:
		player->TakeDamage(pev, pev, DamageInfo(pev->health, DMG_GENERIC).SetIgnoreArmor().SetNoPlayerPush().SetNoPunch());
		break;
	case VALUE_SETTING_ATMAX:
		if (player->pev->health > pev->health)
		{
			player->SetHealth(pev->health, m_allowOverheal);
		}
		break;
	case VALUE_SETTING_ATLEAST:
		if (player->pev->health < pev->health)
		{
			player->SetHealth(pev->health, m_allowOverheal);
		}
		break;
	default:
		if (pev->health > 0)
		{
			player->SetHealth(pev->health, m_allowOverheal);
		}
		break;
	}

	switch (m_armorSetting) {
	case VALUE_SETTING_SET:
		player->SetArmor(pev->armorvalue, m_allowOvercharge);
		break;
	case VALUE_SETTING_ADD:
		player->TakeArmor(this, pev->armorvalue, m_allowOvercharge ? GIVEARMOR_ALLOW_OVERFLOW : GIVEARMOR_GENERIC);
		break;
	case VALUE_SETTING_SUBTRACT:
		player->TakeArmor(this, -pev->armorvalue, m_allowOvercharge ? GIVEARMOR_ALLOW_OVERFLOW : GIVEARMOR_GENERIC);
		break;
	case VALUE_SETTING_ATMAX:
		if (player->pev->armorvalue > pev->armorvalue)
		{
			player->SetArmor(pev->armorvalue, m_allowOvercharge);
		}
		break;
	case VALUE_SETTING_ATLEAST:
		if (player->pev->armorvalue < pev->armorvalue)
		{
			player->SetArmor(pev->armorvalue, m_allowOvercharge);
		}
		break;
	default:
		if (pev->armorvalue > 0)
		{
			player->SetArmor(pev->armorvalue, m_allowOvercharge);
		}
		break;
	}

	if (m_armorStrength > 0)
	{
		player->m_armorStrength = m_armorStrength;
	}

	if (m_suit > 0)
	{
		if (!player->HasSuit())
		{
			int suitSpawnFlags = SF_ITEM_NOFALL;
			switch (m_suitLogon) {
			case 1:
				suitSpawnFlags |= SF_SUIT_SHORTLOGON;
				break;
			case 2:
				suitSpawnFlags |= SF_SUIT_NOLOGON;
				break;
			default:
				break;
			}
			player->GiveNamedItem("item_suit", suitSpawnFlags);
		}
	}
	else if (m_suit < 0)
	{
		player->m_iItemsBits &= ~(PLAYER_ITEM_SUIT);
	}

	if (m_longjump > 0)
	{
		if (player->HasSuit() && !player->m_fLongJump)
		{
			player->GiveNamedItem("item_longjump", SF_ITEM_NOFALL);
		}
	}
	else if (m_longjump < 0)
	{
		player->SetLongjump(false);
	}

	switch (m_suitLight) {
	case SUIT_LIGHT_NOTHING:
		player->RemoveSuitLight();
		break;
	case SUIT_LIGHT_FLASHLIGHT:
		player->SetFlashlightOnly();
		break;
	case SUIT_LIGHT_NVG:
		player->SetNVGOnly();
		break;
	}

	auto setCanisters = [](int& canisters, int count, short setting)
	{
		switch (setting) {
		case VALUE_SETTING_SET:
			canisters = count;
			break;
		case VALUE_SETTING_ADD:
			canisters += count;
			break;
		case VALUE_SETTING_SUBTRACT:
			canisters -= count;
			break;
		case VALUE_SETTING_ATMAX:
			if (canisters > count)
			{
				canisters = count;
			}
			break;
		case VALUE_SETTING_ATLEAST:
			if (canisters < count)
			{
				canisters = count;
			}
			break;
		default:
			if (count > 0)
			{
				canisters = count;
			}
			break;
		}
		if (canisters < 0)
			canisters = 0;
	};

	setCanisters(player->m_antidotes, m_antidotes, m_antidoteSetting);
	setCanisters(player->m_radcans, m_radcans, m_radcanSetting);
	setCanisters(player->m_adrenalines, m_adrenalines, m_adrenalineSetting);

	// Check this before giving ammo as player can get exhaustible weapon along with ammo.
	const bool hadWeapons = player->m_pActiveItem != NULL;

	size_t i;
	for (i=1; i<MAX_AMMO_TYPES; ++i)
	{
		const AmmoType* ammoInfo = g_AmmoRegistry.GetByIndex(i);
		if (ammoInfo)
		{
			if (m_ammoCounts[i] > 0)
				player->GiveAmmo(m_ammoCounts[i], ammoInfo->name);
			else if (m_ammoCounts[i] < 0)
				player->RemoveAmmo(-m_ammoCounts[i], ammoInfo->name);
		}
	}

	for (i=0; i<ARRAYSIZE(m_weapons); ++i)
	{
		if (FStringNull(m_weapons[i]))
			break;
		string_t weaponName = m_weapons[i];
		const int weaponSetting = m_weaponSettings[i];
		if (weaponSetting == WEAPON_SETTING_REMOVE)
		{
			CBasePlayerWeapon* pWeapon = player->GetWeaponByName(STRING(weaponName));
			if (pWeapon)
			{
				pWeapon->DestroyItem();
			}
		}
		else if (weaponSetting == WEAPON_SETTING_GIVE)
		{
			if (!player->HasNamedPlayerItem(STRING(weaponName)))
			{
				player->GiveNamedItem(STRING(weaponName));
			}
		}
		else if (weaponSetting == WEAPON_SETTING_GIVE_ALLOW_DUP)
		{
			player->GiveNamedItem(STRING(weaponName));
		}
	}

	if (!hadWeapons || player->m_pActiveItem == NULL)
		player->SwitchToBestWeapon();

	if (player->m_pActiveItem == NULL)
	{
		player->SendCurWeaponClear();
	}

	SUB_UseTargets(pPlayer);
}


class CGameAutosave : public CPointEntity
{
public:
	void Spawn() override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

void CGameAutosave::Spawn()
{
	if( g_pGameRules->IsMultiplayer() )
	{
		REMOVE_ENTITY( ENT( pev ) );
		return;
	}
	CPointEntity::Spawn();
}

void CGameAutosave::Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	CBasePlayer* pPlayer = g_pGameRules->EffectivePlayer(pActivator);
	if (pev->health > 0) {
		if (pPlayer && pev->health > pPlayer->pev->health)
			return;
	}

	SERVER_COMMAND( "autosave\n" );
}

LINK_ENTITY_TO_CLASS( game_autosave, CGameAutosave )

class CGameNumber : public CPointEntity
{
public:
	void Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value) override;
	bool CalcRatio( CBaseEntity *pLocus, float* outResult ) override
	{
		*outResult = pev->frags;
		return true;
	}
};

void CGameNumber::Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value)
{
	switch( useType )
	{
	case USE_ON:
	case USE_TOGGLE:
		pev->frags++;
		break;
	case USE_OFF:
		pev->frags--;
		break;
	case USE_SET:
		pev->frags = value;
		break;
	}
}

LINK_ENTITY_TO_CLASS( game_number, CGameNumber )

extern int gmsgJournal;

#define SF_GAMEJOURNAL_REPEATABLE 1
#define SF_GAMEJOURNAL_DONT_NOTIFY 2

class CGameJournal : public CPointEntity
{
public:
	void Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value) override
	{
		CBasePlayer* pPlayer = g_pGameRules->EffectivePlayer(pActivator);

		if (pPlayer)
		{
			string_t section = MySection();
			const bool shouldNotify = !FBitSet(pev->spawnflags, SF_GAMEJOURNAL_DONT_NOTIFY);
			if (pPlayer->AddJournalRecord(section, pev->message))
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgJournal, NULL, pPlayer->pev );
				WRITE_BYTE(shouldNotify);
				WRITE_STRING(STRING(section));
				WRITE_STRING(STRING(pev->message));
				MESSAGE_END();
			}
		}
		if (!FBitSet(pev->spawnflags, SF_GAMEJOURNAL_REPEATABLE))
			UTIL_Remove(this);
	}
	virtual string_t MySection() {
		return pev->netname;
	}
};

LINK_ENTITY_TO_CLASS( game_journal, CGameJournal )

extern int gmsgMessageBox;

#define SF_MESSAGEBOX_ALLPLAYERS 0x0001

class CGameMessageBox : public CPointEntity
{
	void KeyValue( KeyValueData *pkvd ) override
	{
		if (FStrEq(pkvd->szKeyName, "position"))
		{
			m_position = ALLOC_STRING(pkvd->szValue);
			pkvd->fHandled = true;
		}
		else if (FStrEq(pkvd->szKeyName, "distance"))
		{
			m_distance = atof(pkvd->szValue);
			pkvd->fHandled = true;
		}
		else
			CPointEntity::KeyValue(pkvd);
	}
	void Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value) override
	{
		if (FBitSet(pev->spawnflags, SF_MESSAGEBOX_ALLPLAYERS))
		{
			for (int i = 1; i <= gpGlobals->maxClients; i++)
			{
				CBaseEntity *pEntity = UTIL_PlayerByIndex( i );
				if (pEntity)
				{
					SetForPlayer((CBasePlayer*)pEntity);
				}
			}
		}
		else
		{
			CBasePlayer* pPlayer = g_pGameRules->EffectivePlayer(pActivator);
			if (pPlayer)
			{
				SetForPlayer(pPlayer);
			}
		}
	}
	void SetForPlayer(CBasePlayer* pPlayer)
	{
		Vector origin = pev->origin;
		float distance = 0.0f;

		if (m_distance > 0.0f)
		{
			distance = m_distance;

			if (!FStringNull(m_position))
			{
				if (!TryCalcLocus_Position(this, pPlayer, STRING(m_position), origin))
				{
					return;
				}
			}

			if ((origin - pPlayer->pev->origin).IsLength2DGreaterThan(distance))
			{
				ALERT(at_warning, "Player is too far from the messagebox origin position\n");
				return;
			}
		}

		const char* messageId = STRING(pev->message);
		if (!messageId || !*messageId)
		{
			ALERT(at_console, "%s: message is empty\n", STRING(pev->classname));
			return;
		}

		if (pPlayer->AddMessageBox(this, origin, distance))
		{
			MESSAGE_BEGIN(MSG_ONE, gmsgMessageBox, nullptr, pPlayer->pev);
			WRITE_BYTE(1);
			WRITE_LONG(entindex());
			WRITE_STRING(STRING(pev->message));
			MESSAGE_END();
		}
	}

	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

	string_t m_position;
	float m_distance;
};

LINK_ENTITY_TO_CLASS( game_messagebox, CGameMessageBox )

TYPEDESCRIPTION CGameMessageBox::m_SaveData[] =
{
	DEFINE_FIELD( CGameMessageBox, m_position, FIELD_STRING ),
	DEFINE_FIELD( CGameMessageBox, m_distance, FIELD_FLOAT )
};

IMPLEMENT_SAVERESTORE( CGameMessageBox, CPointEntity );

extern int gmsgHudHint;

class CEnvHudHint : public CPointEntity
{
public:
	void KeyValue( KeyValueData *pkvd ) override
	{
		if (FStrEq(pkvd->szKeyName, "command"))
		{
			pev->netname = ALLOC_STRING(pkvd->szValue);
			pkvd->fHandled = true;
		}
		else
			CPointEntity::KeyValue(pkvd);
	}
	void Use(CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value) override
	{
		if (FStringNull(pev->netname) && FStringNull(pev->message))
			return;

		CBasePlayer* pPlayer = g_pGameRules->EffectivePlayer(pActivator);
		if (!pPlayer)
			return;

		MESSAGE_BEGIN(MSG_ONE, gmsgHudHint, nullptr, pPlayer->pev);
		WRITE_STRING(STRING(pev->netname));
		WRITE_STRING(STRING(pev->message));
		MESSAGE_END();
	}
};

LINK_ENTITY_TO_CLASS( env_hudhint, CEnvHudHint )
