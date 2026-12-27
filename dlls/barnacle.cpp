/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// barnacle - stationary ceiling mounted 'fishing' monster
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"

#define	BARNACLE_BODY_HEIGHT	44 // how 'tall' the barnacle's model is.
#define BARNACLE_PULL_SPEED		8
#define BARNACLE_KILL_VICTIM_DELAY	5 // how many seconds after pulling prey in to gib them. 

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define	BARNACLE_AE_PUKEGIB	2

class CBarnacleTongueVis : public CPointEntity
{
public:
	void SetObjectCollisionBox()
	{
		pev->absmin = pev->origin + Vector( -16.0f, -16.0f, -m_flAltitude );
		pev->absmax = pev->origin + Vector( 16.0f, 16.0f, 0.0f );
	}

	float m_flAltitude;
};

class CBarnacle : public CBaseMonster
{
public:
	void Spawn() override;
	void Precache() override;
	const char* DefaultModel() override { return "models/barnacle.mdl"; }
	float DefaultHealth() override { return GetSkillValue("barnacle_health"); }
	const char* DefaultDisplayName() override { return "Barnacle"; }
	void Activate() override;
	void UpdateOnRemove() override;
	bool MustAddToFullPack(unsigned char *pSet) override;
	void ReleaseVictim();
	CBaseEntity *TongueTouchEnt( float *pflLength );
	int DefaultClassify() override;
	Vector DefaultMinHullSize() override { return Vector( -16.0f, -16.0f, -32.0f ); }
	Vector DefaultMaxHullSize() override { return Vector( 16.0f, 16.0f, 0.0f ); }
	void PukeOneGib();
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void EXPORT BarnacleThink();
	void EXPORT WaitTillDead();
	bool IsAttackingCloakWise() override;
	KilledResult Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib ) override;
	DamageInfo DefaultTransformDamageInfo(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo) override;
	TakeDamageResult TakeDamage(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& damageInfo) override;
	void PainSound() override;
	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int DefaultSizeForGrapple() override { return GRAPPLE_FIXED; }

	float m_flAltitude;
	float m_flKillVictimTime;
	int m_cGibs;		// barnacle loads up on gibs each time it kills something.
	bool m_fTongueExtended;
	bool m_fLiftingPrey;
	float m_flTongueAdj;
	CBarnacleTongueVis* m_pTongueVis;

	static const NamedSoundScript biteSoundScript;
	static const NamedSoundScript chewSoundScript;
	static const NamedSoundScript alertSoundScript;
	static const NamedSoundScript dieSoundScript;
	static const NamedSoundScript painSoundScript;
};

LINK_ENTITY_TO_CLASS( monster_barnacle, CBarnacle )

TYPEDESCRIPTION	CBarnacle::m_SaveData[] =
{
	DEFINE_FIELD( CBarnacle, m_flAltitude, FIELD_FLOAT ),
	DEFINE_FIELD( CBarnacle, m_flKillVictimTime, FIELD_TIME ),
	DEFINE_FIELD( CBarnacle, m_cGibs, FIELD_INTEGER ),// barnacle loads up on gibs each time it kills something.
	DEFINE_FIELD( CBarnacle, m_fTongueExtended, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBarnacle, m_fLiftingPrey, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBarnacle, m_flTongueAdj, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CBarnacle, CBaseMonster )

const NamedSoundScript CBarnacle::biteSoundScript = {
	CHAN_WEAPON,
	{"barnacle/bcl_bite3.wav"},
	"Barnacle.Bite"
};

const NamedSoundScript CBarnacle::chewSoundScript = {
	CHAN_WEAPON,
	{"barnacle/bcl_chew1.wav", "barnacle/bcl_chew2.wav", "barnacle/bcl_chew3.wav"},
	"Barnacle.Chew"
};

const NamedSoundScript CBarnacle::alertSoundScript = {
	CHAN_WEAPON,
	{"barnacle/bcl_alert2.wav"},
	"Barnacle.Alert"
};

const NamedSoundScript CBarnacle::dieSoundScript = {
	CHAN_WEAPON,
	{"barnacle/bcl_die1.wav", "barnacle/bcl_die3.wav"},
	"Barnacle.Die"
};

const NamedSoundScript CBarnacle::painSoundScript = {
	CHAN_WEAPON,
	{},
	"Barnacle.Pain"
};

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int CBarnacle::DefaultClassify()
{
	return CLASS_ALIEN_MONSTER;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//
// Returns number of events handled, 0 if none.
//=========================================================
void CBarnacle::PukeOneGib()
{
	Visual gibVisual = MyGibVisual();
	if (gibVisual.model && FStrEq(gibVisual.model, "models/hgibs.mdl"))
	{
		CGib::SpawnHumanGibs(pev, 1, gibVisual);
	}
	else
	{
		CGib::SpawnRandomGibs(pev, 1, gibVisual);
	}
}

void CBarnacle::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case BARNACLE_AE_PUKEGIB:
	{
		PukeOneGib();
	}
		break;
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// Spawn
//=========================================================
void CBarnacle::Spawn()
{
	Precache();

	SetMyModel();
	SetMySize();

	pev->solid = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_NONE;
	pev->takedamage = DAMAGE_AIM;
	SetMyBloodColor( BLOOD_COLOR_RED );
	pev->effects = EF_INVLIGHT; // take light from the ceiling
	SetMyHealth();
	SetMyFieldOfView(0.5f);// indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState = MONSTERSTATE_NONE;
	m_flKillVictimTime = 0.0f;
	m_cGibs = 0;
	m_fLiftingPrey = false;
	m_flTongueAdj = -100.0f;

	InitBoneControllers();

	SetActivity( ACT_IDLE );

	SetThink( &CBarnacle::BarnacleThink );
	pev->nextthink = gpGlobals->time + 0.5f;

	pev->max_health = pev->health;
	UTIL_SetOrigin( pev, pev->origin );

	InitUncloakedRenderamt();
}

DamageInfo CBarnacle::DefaultTransformDamageInfo(entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo &inputDamageInfo)
{
	DamageInfo damageInfo = inputDamageInfo;
	if (damageInfo.type & DMG_CLUB)
	{
		damageInfo.damage = pev->health;
	}
	return damageInfo;
}

TakeDamageResult CBarnacle::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& inputDamageInfo )
{
	float prevHealth = pev->health;
	TakeDamageResult takeDamageResult = CBaseMonster::TakeDamage(pevInflictor, pevAttacker, inputDamageInfo);

	if (pev->health < prevHealth)
		m_bForceTakeDamageTriggerCondition = true;

	return takeDamageResult;
}

void CBarnacle::PainSound()
{
	EmitSoundScript(painSoundScript);
}

//=========================================================
//=========================================================
void CBarnacle::BarnacleThink()
{
	CBaseEntity *pTouchEnt;
	CBaseMonster *pVictim;
	float flLength;
	pev->nextthink = gpGlobals->time + 0.1f;
	FCheckAITrigger();
	GlowShellUpdate();
	HandlePassiveRegeneration();
	HandlePowerShieldRecharge();
	HandleCloaking();

	if( m_hEnemy != 0 )
	{
		CBaseEntity* pPrey = m_hEnemy;

		const Vector enemyOrigin = pPrey->pev->origin;
		bool outOfReach = enemyOrigin.x < pev->origin.x - 32 || enemyOrigin.x > pev->origin.x + 32 ||
						  enemyOrigin.y < pev->origin.y - 32 || enemyOrigin.y > pev->origin.y + 32;

		bool enemyIsAlive = pPrey->IsAlive();

		// barnacle has prey.
		if (!enemyIsAlive || outOfReach || IRelationship(pPrey) == R_AL)
		{
			if (enemyIsAlive)
				ReleaseVictim();
			// someone (maybe even the barnacle) killed the prey. Reset barnacle.
			m_fLiftingPrey = false;// indicate that we're not lifting prey.
			m_hEnemy = 0;
			return;
		}

		if (FBitSet(pPrey->pev->flags, FL_CLIENT) && pPrey->pev->movetype == MOVETYPE_NOCLIP)
		{
			m_fLiftingPrey = false;
			ReleaseVictim();
			m_hEnemy = 0;
			return;
		}

		if( m_fLiftingPrey )
		{
			if( pPrey != 0 && pPrey->pev->deadflag != DEAD_NO )
			{
				// crap, someone killed the prey on the way up.
				m_hEnemy = NULL;
				m_fLiftingPrey = false;
				return;
			}

			// still pulling prey.
			Vector vecNewEnemyOrigin = pPrey->pev->origin;
			const float neckOffset = pPrey->pev->view_ofs.z - 8;
			const float neckLevel = vecNewEnemyOrigin.z + neckOffset;
			vecNewEnemyOrigin.x = pev->origin.x;
			vecNewEnemyOrigin.y = pev->origin.y;

			// guess as to where their neck is
			vecNewEnemyOrigin.x -= 6.0f * std::cos( pPrey->pev->angles.y * M_PI_F / 180.0f );
			vecNewEnemyOrigin.y -= 6.0f * std::sin( pPrey->pev->angles.y * M_PI_F / 180.0f );

			m_flAltitude -= BARNACLE_PULL_SPEED;
			vecNewEnemyOrigin.z += BARNACLE_PULL_SPEED;

			bool touchedCeiling = false;
			if (vecNewEnemyOrigin.z + pPrey->pev->maxs.z >= pev->origin.z)
			{
				touchedCeiling = true;
				vecNewEnemyOrigin.z = pev->origin.z - pPrey->pev->maxs.z - 1.0f;
			}

			if( touchedCeiling || std::fabs( pev->origin.z - neckLevel ) < BARNACLE_BODY_HEIGHT )
			{
				// prey has just been lifted into position ( if the victim origin + eye height + 8 is higher than the bottom of the barnacle, it is assumed that the head is within barnacle's body )
				m_fLiftingPrey = false;

				EmitSoundScript(biteSoundScript);

				pVictim = pPrey->MyMonsterPointer();

				m_flKillVictimTime = gpGlobals->time + 10.0f;// now that the victim is in place, the killing bite will be administered in 10 seconds.

				if( pVictim )
				{
					pVictim->BarnacleVictimBitten( pev );
					SetActivity( ACT_EAT );
				}
			}

			UTIL_SetOrigin( pPrey->pev, vecNewEnemyOrigin );
		}
		else
		{
			// prey is lifted fully into feeding position and is dangling there.
			pVictim = pPrey->MyMonsterPointer();

			if( m_flKillVictimTime != -1.0f && gpGlobals->time > m_flKillVictimTime )
			{
				// kill!
				if( pVictim )
				{
					pVictim->TakeDamage( pev, pev, DamageInfo(pVictim->pev->health, DMG_SLASH).SetGibPolicy(GIB_ALWAYS) );
					m_cGibs = 3;
				}

				return;
			}

			// bite prey every once in a while
			if( pVictim && ( RANDOM_LONG( 0, 49 ) == 0 ) )
			{
				EmitSoundScript(chewSoundScript);
				pVictim->BarnacleVictimBitten( pev );
			}
		}
	}
	else
	{
		// barnacle has no prey right now, so just idle and check to see if anything is touching the tongue.
		// If idle and no nearby client, don't think so often
		if (!FBitSet(pev->spawnflags, SF_MONSTER_ACT_OUT_OF_PVS))
		{
			if (FNullEnt(FIND_CLIENT_IN_PVS(edict())) &&
				(!m_pTongueVis || FNullEnt(FIND_CLIENT_IN_PVS(m_pTongueVis->edict())))
				)
				pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 1.0f, 1.5f );	// Stagger a bit to keep barnacles from thinking on the same frame
		}

		if( m_fSequenceFinished )
		{
			// this is done so barnacle will fidget.
			SetActivity ( ACT_IDLE );
			m_flTongueAdj = -100;
		}

		if( m_cGibs && RANDOM_LONG( 0, 99 ) == 1 )
		{
			// cough up a gib.
			PukeOneGib();
			m_cGibs--;

			EmitSoundScript(chewSoundScript);
		}

		pTouchEnt = TongueTouchEnt( &flLength );

		if( pTouchEnt != NULL && m_fTongueExtended )
		{
			// tongue is fully extended, and is touching someone.
			if( pTouchEnt->FBecomeProne() )
			{
				EmitSoundScript(alertSoundScript);

				SetSequenceByName( "attack1" );
				m_flTongueAdj = -20.0f;

				m_hEnemy = pTouchEnt;

				pTouchEnt->pev->movetype = MOVETYPE_FLY;
				pTouchEnt->pev->velocity = g_vecZero;
				pTouchEnt->pev->basevelocity = g_vecZero;
				pTouchEnt->pev->origin.x = pev->origin.x;
				pTouchEnt->pev->origin.y = pev->origin.y;

				m_fLiftingPrey = true;// indicate that we should be lifting prey.
				m_flKillVictimTime = -1;// set this to a bogus time while the victim is lifted.

				m_flAltitude = pev->origin.z - pTouchEnt->EyePosition().z;
			}
		}
		else
		{
			// calculate a new length for the tongue to be clear of anything else that moves under it. 
			if( m_flAltitude < flLength )
			{
				// if tongue is higher than is should be, lower it kind of slowly.
				m_flAltitude += BARNACLE_PULL_SPEED;
				m_fTongueExtended = false;
			}
			else
			{
				m_flAltitude = flLength;
				m_fTongueExtended = true;
			}
		}
	}

	// ALERT( at_console, "tounge %f\n", m_flAltitude + m_flTongueAdj );
	SetBoneController( 0, -( m_flAltitude + m_flTongueAdj ) );
	StudioFrameAdvance( 0.1f );

	if (m_pTongueVis)
	{
		m_pTongueVis->m_flAltitude = m_flAltitude;
		UTIL_SetOrigin(m_pTongueVis->pev, pev->origin);
	}
}

bool CBarnacle::IsAttackingCloakWise()
{
	return m_hEnemy != 0;
}

//=========================================================
// Killed.
//=========================================================
KilledResult CBarnacle::Killed(entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib )
{
	if (!HasMemory(bits_MEMORY_KILLED))
		OnDying(false, CBaseEntity::OwnInstance(pevAttacker));

	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	pev->deadflag = DEAD_DEAD;

	ReleaseVictim();

	EmitSoundScript(dieSoundScript);

	SetActivity( ACT_DIESIMPLE );
	SetBoneController( 0, 0 );

	StudioFrameAdvance( 0.1f );

	pev->nextthink = gpGlobals->time + 0.1f;
	SetThink( &CBarnacle::WaitTillDead );
	return KilledResult();
}

//=========================================================
//=========================================================
void CBarnacle::WaitTillDead()
{
	pev->nextthink = gpGlobals->time + 0.1f;
	FCheckAITrigger();
	GlowShellUpdate();
	HandleCloaking();

	float flInterval = StudioFrameAdvance( 0.1f );
	DispatchAnimEvents( flInterval );

	if( m_fSequenceFinished )
	{
		// death anim finished. 
		StopAnimation();
		SetThink( NULL );

		if (ShouldFadeOnDeath())
			SUB_StartFadeOut();
	}
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CBarnacle::Precache()
{
	PrecacheEntityResources();

	RegisterAndPrecacheSoundScript(alertSoundScript);//happy, lifting food up
	RegisterAndPrecacheSoundScript(biteSoundScript);//just got food to mouth
	RegisterAndPrecacheSoundScript(chewSoundScript);
	RegisterAndPrecacheSoundScript(dieSoundScript);
	RegisterAndPrecacheSoundScript(painSoundScript);

	PRECACHE_MODEL("sprites/iunknown.spr");
}

void CBarnacle::Activate()
{
	m_pTongueVis = GetClassPtr((CBarnacleTongueVis*)nullptr);
	SET_MODEL(m_pTongueVis->edict(), "sprites/iunknown.spr");
	m_pTongueVis->pev->rendermode = kRenderTransAlpha;
	m_pTongueVis->pev->renderamt = 0;
	m_pTongueVis->m_flAltitude = m_flAltitude;
	UTIL_SetOrigin(m_pTongueVis->pev, pev->origin);

	CBaseMonster::Activate();
}

void CBarnacle::UpdateOnRemove()
{
	ReleaseVictim();
	UTIL_RemoveAndClean(m_pTongueVis);

	CBaseMonster::UpdateOnRemove();
}

bool CBarnacle::MustAddToFullPack(unsigned char *pSet)
{
	return (m_pTongueVis && ENGINE_CHECK_VISIBILITY(m_pTongueVis->edict(), pSet) != 0) ||
		   CBaseMonster::MustAddToFullPack(pSet);
}

void CBarnacle::ReleaseVictim()
{
	if (m_hEnemy != 0)
	{
		CBaseMonster* pVictim = m_hEnemy->MyMonsterPointer();
		if( pVictim )
			pVictim->BarnacleVictimReleased();
	}
}

//=========================================================
// TongueTouchEnt - does a trace along the barnacle's tongue
// to see if any entity is touching it. Also stores the length
// of the trace in the int pointer provided.
//=========================================================
#define BARNACLE_CHECK_SPACING	8.0f
CBaseEntity *CBarnacle::TongueTouchEnt( float *pflLength )
{
	TraceResult tr;
	float length;

	// trace once to hit architecture and see if the tongue needs to change position.
	UTIL_TraceLine( pev->origin, pev->origin - Vector ( 0.0f, 0.0f, 2048.0f ), ignore_monsters, ENT( pev ), &tr );
	length = std::fabs( pev->origin.z - tr.vecEndPos.z );
	if( pflLength )
	{
		*pflLength = length;
	}

	Vector delta = Vector( BARNACLE_CHECK_SPACING, BARNACLE_CHECK_SPACING, 0.0f );
	Vector mins = pev->origin - delta;
	Vector maxs = pev->origin + delta;
	maxs.z = pev->origin.z;
	mins.z -= length;

	CBaseEntity *pList[10];
	int count = UTIL_EntitiesInBox( pList, 10, mins, maxs, ( FL_CLIENT | FL_MONSTER ) );
	if( count )
	{
		for( int i = 0; i < count; i++ )
		{
			// only clients and monsters
			if( pList[i] != this && IRelationship( pList[i] ) > R_NO && pList[ i ]->pev->deadflag == DEAD_NO )	// this ent is one of our enemies. Barnacle tries to eat it.
			{
				return pList[i];
			}
		}
	}

	return NULL;
}
