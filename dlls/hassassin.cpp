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
// hassassin - Human assassin, fast and stealthy
//=========================================================

#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"followingmonster.h"
#include	"combat.h"
#include	"ggrenade.h"
#include	"soundent.h"
#include	"scripted.h"
#include	"game.h"
#include	"gamerules.h"
#include	"graphic_debug.h"
#include	"studio.h"

//=========================================================
// monster-specific schedule types
//=========================================================
enum
{
	SCHED_ASSASSIN_EXPOSED = LAST_FOLLOWINGMONSTER_SCHEDULE + 1,// cover was blown.
	SCHED_ASSASSIN_JUMP,	// fly through the air
	SCHED_ASSASSIN_JUMP_ATTACK,	// fly through the air and shoot
	SCHED_ASSASSIN_JUMP_LAND, // hit and run away
};

//=========================================================
// Monster's Anim Events Go Here
//=========================================================
#define		ASSASSIN_AE_SHOOT1	1
#define		ASSASSIN_AE_TOSS1	2
#define		ASSASSIN_AE_JUMP	3

#define bits_MEMORY_BADJUMP		( bits_MEMORY_CUSTOM1 )

#define HASSASSIN_JUMP_HEIGHT 160.0f

class CHAssassin : public CFollowingMonster
{
public:
	void Spawn() override;
	void Precache() override;
	void CheckModelSequences();
	const char* DefaultModel() override { return "models/hassassin.mdl"; }
	float DefaultHealth() override { return GetSkillValue("hassassin_health"); }
	void SetYawSpeed() override;
	int DefaultClassify() override;
	const char* DefaultDisplayName() override { return "Female Assassin"; }
	const char* ReverseRelationshipModel() override { return "models/hassassinf.mdl"; }
	int DefaultISoundMask() override;
	void Shoot();
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	Schedule_t *GetSchedule() override;
	Schedule_t *GetScheduleOfType( int Type ) override;
	bool DefaultInterestedInCoverFromDanger() override { return true; }
	bool CheckMeleeAttack1( float flDot, float flDist ) override;	// jump
	bool CheckMeleeAttack2( float flDot, float flDist ) override;
	bool CheckRangeAttack1( float flDot, float flDist ) override;	// shoot
	bool CheckRangeAttack2( float flDot, float flDist ) override;	// throw grenade
	void StartTask( Task_t *pTask ) override;
	void RunAI() override;
	bool PlayUseSentence() override;
	bool PlayUnUseSentence() override;
	bool PlayFriendlyFireComplaint() override;
	void DeathSound() override;
	void IdleSound() override;
	PainSoundRule DefaultPainSoundRule() override;
	void PainSound() override;
	CUSTOM_SCHEDULES

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int DefaultSizeForGrapple() override { return GRAPPLE_MEDIUM; }
	Vector DefaultMinHullSize() override { return VEC_HUMAN_HULL_MIN; }
	Vector DefaultMaxHullSize() override { return VEC_HUMAN_HULL_MAX; }

	bool CanCloakByDefault() override {
		return GetSkillValueRange("hassassin_cloaking").min != 0;
	}
	float JumpSpeedFactor(float jumpHeight = HASSASSIN_JUMP_HEIGHT) const
	{
		auto result = CalcLaunchToHeight(jumpHeight);
		return result.speed / jumpHeight;
	}
	bool CanJumpFreelyByDefault() override {
		return true;
	}
	int DefaultJumpAnimationEvent() override {
		return ASSASSIN_AE_JUMP;
	}
	int DefaultJumpUpSequence() override {
		return LookupSequence("fly_up");
	}
	int DefaultJumpDownSequence() override {
		return LookupSequence("fly_down");
	}
	int DefaultAttackDuringJumpSequence() override {
		return LookupSequence("fly_attack");
	}
	int LookupJumpActivity() override {
		return LookupActivity(ACT_HOP);
	}

	bool DefaultWantsInvestigateSounds() override {
		return true;
	}

	float m_flLastShot;
	float m_flDiviation;

	float m_flNextGrenadeCheck;
	Vector	m_vecTossVelocity;
	bool m_fThrowGrenade;

	int m_iFrustration;
	float m_nextWalkFootstep;

	int m_iShell;

	bool m_hasMeleeAttack2;

	static const NamedSoundScript shotSoundScript;
	static const NamedSoundScript cloakSoundScript;
	static const NamedSoundScript footstepSoundScript;

	static const NamedSoundScript painSoundScript;
	static const NamedSoundScript dieSoundScript;
	static const NamedSoundScript useSoundScript;
	static const NamedSoundScript unuseSoundScript;
	static const NamedSoundScript friendlyFireComplaintSoundScript;
};

LINK_ENTITY_TO_CLASS( monster_human_assassin, CHAssassin )

TYPEDESCRIPTION	CHAssassin::m_SaveData[] =
{
	DEFINE_FIELD( CHAssassin, m_flLastShot, FIELD_TIME ),
	DEFINE_FIELD( CHAssassin, m_flDiviation, FIELD_FLOAT ),

	DEFINE_FIELD( CHAssassin, m_flNextGrenadeCheck, FIELD_TIME ),
	DEFINE_FIELD( CHAssassin, m_vecTossVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( CHAssassin, m_fThrowGrenade, FIELD_BOOLEAN ),

	DEFINE_FIELD( CHAssassin, m_iFrustration, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CHAssassin, CFollowingMonster )

const NamedSoundScript CHAssassin::shotSoundScript = {
	CHAN_WEAPON,
	{"weapons/pl_gun1.wav", "weapons/pl_gun2.wav"},
	FloatRange(0.6f, 0.8f),
	ATTN_NORM,
	"HAssassin.Shot"
};

const NamedSoundScript CHAssassin::footstepSoundScript = {
	CHAN_BODY,
	{"player/pl_step1.wav", "player/pl_step2.wav", "player/pl_step3.wav", "player/pl_step4.wav"},
	0.5f,
	ATTN_NORM,
	"HAssassin.Footstep"
};

const NamedSoundScript CHAssassin::cloakSoundScript = {
	CHAN_BODY,
	{"debris/beamstart1.wav"},
	0.2f,
	ATTN_NORM,
	"HAssassin.Cloak"
};

const NamedSoundScript CHAssassin::painSoundScript = {
	CHAN_VOICE,
	{},
	"HAssassin.Pain"
};

const NamedSoundScript CHAssassin::dieSoundScript = {
	CHAN_VOICE,
	{},
	"HAssassin.Die"
};

const NamedSoundScript CHAssassin::useSoundScript = {
	CHAN_VOICE,
	{"HA_OK"},
	"HAssassin.Use"
};

const NamedSoundScript CHAssassin::unuseSoundScript = {
	CHAN_VOICE,
	{"HA_WAIT"},
	"HAssassin.UnUse"
};

const NamedSoundScript CHAssassin::friendlyFireComplaintSoundScript = {
	CHAN_VOICE,
	{},
	"HAssassin.FriendlyFireComplaint"
};

bool CHAssassin::PlayUseSentence()
{
	return PlaySpokenSoundScript(useSoundScript);
}

bool CHAssassin::PlayUnUseSentence()
{
	return PlaySpokenSoundScript(unuseSoundScript);
}

bool CHAssassin::PlayFriendlyFireComplaint()
{
	return PlaySpokenSoundScript(friendlyFireComplaintSoundScript);
}

//=========================================================
// DieSound
//=========================================================
void CHAssassin::DeathSound()
{
	EmitSoundScript(dieSoundScript);
}

//=========================================================
// IdleSound
//=========================================================
void CHAssassin::IdleSound()
{
}

PainSoundRule CHAssassin::DefaultPainSoundRule()
{
	PainSoundRule rule;
	rule.delay = 1.0f;
	return rule;
}

void CHAssassin::PainSound()
{
	EmitSoundScript(painSoundScript);
}

//=========================================================
// ISoundMask - returns a bit mask indicating which types
// of sounds this monster regards. 
//=========================================================
int CHAssassin::DefaultISoundMask() 
{
	return	bits_SOUND_WORLD |
		bits_SOUND_COMBAT |
		bits_SOUND_DANGER |
		bits_SOUND_PLAYER;
}

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int CHAssassin::DefaultClassify()
{
	if (g_modFeatures.blackops_classify)
		return CLASS_HUMAN_BLACKOPS;
	return CLASS_HUMAN_MILITARY;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CHAssassin::SetYawSpeed()
{
	int ys;

	switch( m_Activity )
	{
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 360;
		break;
	default:	
		ys = 360;
		break;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// Shoot
//=========================================================
void CHAssassin::Shoot()
{
	if( m_hEnemy == 0 && !m_pCine )
	{
		return;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir = ShootAtEnemy( vecShootOrigin );

	if( m_flLastShot + 2.0f < gpGlobals->time )
	{
		m_flDiviation = 0.10f;
	}
	else
	{
		m_flDiviation -= 0.01f;
		if( m_flDiviation < 0.02f )
			m_flDiviation = 0.02f;
	}
	m_flLastShot = gpGlobals->time;

	UTIL_MakeVectors( pev->angles );

	Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) + gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
	EjectBrass( pev->origin + gpGlobals->v_up * 32 + gpGlobals->v_forward * 12, vecShellVelocity, pev->angles.y, m_iShell, TE_BOUNCE_SHELL );
	FireBullets( 1, vecShootOrigin, vecShootDir, Vector( m_flDiviation, m_flDiviation, m_flDiviation ), 2048, GetSkillValue("9mm_bullet") ); // shoot +-8 degrees

	EmitSoundScript(shotSoundScript);

	pev->effects |= EF_MUZZLEFLASH;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );

	if (m_cClipSize > 0)
		m_cAmmoLoaded--;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//
// Returns number of events handled, 0 if none.
//=========================================================
void CHAssassin::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case ASSASSIN_AE_SHOOT1:
		ReportFireAnimEvent(pEvent->event);
		Shoot();
		break;
	case ASSASSIN_AE_TOSS1:
		{
			UTIL_MakeVectors( pev->angles );
			Vector vecGunPosition = pev->origin + gpGlobals->v_forward * 34 + Vector (0, 0, 32);
			//LRC
			if (m_pCine && m_pCine->IsAction())
			{
				Vector vecToss;
				if (m_pCine->PreciseAttack() && m_hTargetEnt != 0)
				{
					vecToss = VecCheckToss( pev, vecGunPosition, m_hTargetEnt->pev->origin, 0.5f, 0.0f );
					//if (vecToss != g_vecZero)
					//	ALERT(at_console,"Assassin %s throws precise grenade\n",STRING(pev->targetname));
				}
				else
				{
					//ALERT(at_console,"Assassin %s throws nonprecise grenade\n",STRING(pev->targetname));
					// what speed would be best to use, here? Borrowing the hgrunt grenade speed seems silly...
					vecToss = ((gpGlobals->v_forward*0.5)+(gpGlobals->v_up*0.5)).Normalize()*GetSkillValue("hgrunt_gspeed");
				}
				CGrenade::ShootTimed( this, vecGunPosition, vecToss, 2.0f, GetProjectileOverrides() );
			}
			else
				CGrenade::ShootTimed( this, vecGunPosition, m_vecTossVelocity, 2.0f, GetProjectileOverrides() );

			m_flNextGrenadeCheck = gpGlobals->time + 6.0f;// wait six seconds before even looking again to see if a grenade can be thrown.
			m_fThrowGrenade = false;
			// !!!LATER - when in a group, only try to throw grenade if ordered.
		}
		break;
	case ASSASSIN_AE_JUMP:
		{
			// ALERT( at_console, "jumping");
			UTIL_MakeAimVectors( pev->angles );
			pev->movetype = MOVETYPE_TOSS;
			pev->flags &= ~FL_ONGROUND;
			if (m_pCine) //LRC...
			{
				pev->velocity = g_vecZero;
				if (m_pCine->PreciseAttack() && m_hTargetEnt != 0)
				{
					const Vector vecToReach = m_hTargetEnt->pev->origin + Vector(0, 0, 50);
					pev->velocity = VecCheckToss(pev, pev->origin, vecToReach);
					//if (pev->velocity != g_vecZero)
					//	ALERT(at_console,"Precise jump for assassin %s\n",STRING(pev->targetname));
					//else
					//	ALERT(at_console,"Precise jump failed. ");
				}
				if (pev->velocity == g_vecZero)
				{ // just jump, it doesn't matter where to.
					//ALERT(at_console,"Nonprecise jump for assassin %s\n",STRING(pev->targetname));
					UTIL_MakeVectors(pev->angles);
					Vector vecDest = pev->origin + (gpGlobals->v_forward * 32);
					vecDest.z += HASSASSIN_JUMP_HEIGHT; // don't forget to jump into the air, now...
					pev->velocity = (vecDest - pev->origin) * JumpSpeedFactor();
				}
			}
			else
				MakeCurrentJump();
			m_flNextJump = gpGlobals->time + 3.0f;
		}
		return;
	default:
		CFollowingMonster::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// Spawn
//=========================================================
void CHAssassin::Spawn()
{
	Precache();

	SetMyModel();
	SetMySize();

	pev->solid		= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	SetMyBloodColor( BLOOD_COLOR_RED );
	pev->effects		= 0;
	SetMyHealth();
	SetMyFieldOfView(VIEW_FIELD_WIDE); // indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState		= MONSTERSTATE_NONE;
	m_afCapability		= bits_CAP_MELEE_ATTACK1;
	SetMySquadCapabilities();
	SetMyCanOpenDoors(true);
	pev->friction		= 1;

	m_HackedGunPos		= Vector( 0, 24, 48 );

	UpdateClipSizeForWeapon(m_cClipSize);
	m_cAmmoLoaded = m_cClipSize;

	ResetTalkWaitTime();
	FollowingMonsterInit();

	CheckModelSequences();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CHAssassin::Precache()
{
	PrecacheEntityResources();

	RegisterAndPrecacheSoundScript(shotSoundScript);
	RegisterAndPrecacheSoundScript(footstepSoundScript);
	RegisterAndPrecacheSoundScript(cloakSoundScript);

	RegisterAndPrecacheSoundScript(painSoundScript);
	RegisterAndPrecacheSoundScript(dieSoundScript);
	RegisterAndPrecacheSoundScript(useSoundScript);
	RegisterAndPrecacheSoundScript(unuseSoundScript);
	RegisterAndPrecacheSoundScript(friendlyFireComplaintSoundScript);

	UTIL_PrecacheOther("grenade", GetProjectileOverrides());

	m_iShell = PRECACHE_MODEL( "models/shell.mdl" );// brass shell

	if (pev->modelindex)
		CheckModelSequences();
}

void CHAssassin::CheckModelSequences()
{
	const EntTemplate* entTemplate = GetMyEntTemplate();
	if (!entTemplate)
		return;

	void *pmodel = GET_MODEL_PTR(ENT(pev));
	if (!pmodel)
		return;

	studiohdr_t *pstudiohdr = (studiohdr_t *)pmodel;

	m_hasMeleeAttack2 = false;
	mstudioseqdesc_t *pseqdesc = (mstudioseqdesc_t *)( (byte *)pstudiohdr + pstudiohdr->seqindex );
	for (int i = 0; i < pstudiohdr->numseq && !m_hasMeleeAttack2; ++i)
	{
		if (pseqdesc[i].activity == ACT_MELEE_ATTACK2)
		{
			if (pseqdesc[i].numevents > 0)
			{
				mstudioevent_t *pevent = (mstudioevent_t *)( (byte *)pstudiohdr + pseqdesc[i].eventindex );
				for (int j = 0; j < pseqdesc[i].numevents; ++j)
				{
					const EntTemplate::TraceHullAttack* traceHullAttack = entTemplate->GetTraceHullAttackForEvent(pevent[j].event);
					if (traceHullAttack)
					{
						m_hasMeleeAttack2 = true;
						break;
					}
				}
			}
			else
			{
				break;
			}
		}
	}
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

//=========================================================
// Fail Schedule
//=========================================================
Task_t tlAssassinFail[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
	{ TASK_WAIT_FAIL_FACE_ENEMY, 0.0f },
	// { TASK_WAIT_PVS, (float)0 },
	{ TASK_SET_SCHEDULE, (float)SCHED_CHASE_ENEMY },
};

Schedule_t slAssassinFail[] =
{
	{
		tlAssassinFail,
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_PROVOKED |
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_CAN_RANGE_ATTACK2 |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_NEW_ENEMY |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER |
		bits_SOUND_PLAYER_IF_NOT_ALLY,
		"AssassinFail"
	},
};

//=========================================================
// Enemy exposed Agrunt's cover
//=========================================================
Task_t tlAssassinExposed[] =
{
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_RANGE_ATTACK1, (float)0 },
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_ASSASSIN_JUMP },
	{ TASK_SET_SCHEDULE, (float)SCHED_TAKE_COVER_FROM_ENEMY	},
};

Schedule_t slAssassinExposed[] =
{
	{
		tlAssassinExposed,
		bits_COND_CAN_MELEE_ATTACK1,
		0,
		"AssassinExposed",
	},
};

//=========================================================
// Take cover from enemy! Tries lateral cover before node 
// cover! 
//=========================================================
Task_t	tlAssassinTakeCoverFromEnemy[] =
{
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_WAIT, (float)0.1 },
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_RANGE_ATTACK1 },
	{ TASK_FIND_COVER_FROM_ENEMY, (float)0 },
	{ TASK_RUN_PATH, (float)0 },
	{ TASK_WAIT_FOR_MOVEMENT, (float)0 },
	{ TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
	{ TASK_FACE_ENEMY, (float)0 },
};

Schedule_t slAssassinTakeCoverFromEnemy[] =
{
	{
		tlAssassinTakeCoverFromEnemy,
		bits_COND_NEW_ENEMY |
		bits_COND_CAN_MELEE_ATTACK1 |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"AssassinTakeCoverFromEnemy"
	},
};

//=========================================================
// Take cover from enemy! Tries lateral cover before node 
// cover! 
//=========================================================
Task_t tlAssassinTakeCoverFromEnemy2[] =
{
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_WAIT, (float)0.1 },
	{ TASK_FACE_ENEMY, (float)0 },
	{ TASK_RANGE_ATTACK1, (float)0 },
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_RANGE_ATTACK2 },
	{ TASK_FIND_FAR_NODE_COVER_FROM_ENEMY, (float)384 },
	{ TASK_RUN_PATH, (float)0 },
	{ TASK_WAIT_FOR_MOVEMENT, (float)0 },
	{ TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
	{ TASK_FACE_ENEMY, (float)0 },
};

Schedule_t slAssassinTakeCoverFromEnemy2[] =
{
	{
		tlAssassinTakeCoverFromEnemy2,
		bits_COND_NEW_ENEMY |
		bits_COND_CAN_MELEE_ATTACK2 |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"AssassinTakeCoverFromEnemy2"
	},
};

//=========================================================
// hide from the loudest sound source
//=========================================================
Task_t tlAssassinTakeCoverFromBestSound[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_MELEE_ATTACK1 },
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_FIND_COVER_FROM_BEST_SOUND, (float)0 },
	{ TASK_RUN_PATH, (float)0 },
	{ TASK_WAIT_FOR_MOVEMENT, (float)0 },
	{ TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
	{ TASK_TURN_LEFT, (float)179 },
};

Schedule_t slAssassinTakeCoverFromBestSound[] =
{
	{
		tlAssassinTakeCoverFromBestSound,
		bits_COND_NEW_ENEMY,
		0,
		"AssassinTakeCoverFromBestSound"
	},
};

//=========================================================
// AlertIdle Schedules
//=========================================================
Task_t tlAssassinHide[] =
{
	{ TASK_STOP_MOVING, 0 },
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
	{ TASK_WAIT, (float)2 },
	{ TASK_SET_SCHEDULE, (float)SCHED_CHASE_ENEMY },
};

Schedule_t slAssassinHide[] =
{
	{
		tlAssassinHide,
		bits_COND_NEW_ENEMY |
		bits_COND_SEE_ENEMY |
		bits_COND_SEE_FEAR |
		bits_COND_LIGHT_DAMAGE |
		bits_COND_HEAVY_DAMAGE |
		bits_COND_PROVOKED |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"AssassinHide"
	},
};

//=========================================================
// HUNT Schedules
//=========================================================
Task_t tlAssassinHunt[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_CHASE_ENEMY_FAILED },
	{ TASK_GET_PATH_TO_ENEMY, (float)0 },
	{ TASK_RUN_PATH, (float)0 },
	{ TASK_WAIT_FOR_MOVEMENT, (float)0 },
};

Schedule_t slAssassinHunt[] =
{
	{
		tlAssassinHunt,
		bits_COND_NEW_ENEMY |
		bits_COND_ENEMY_DEAD |
		// bits_COND_SEE_ENEMY |
		bits_COND_CAN_RANGE_ATTACK1 |
		bits_COND_HEAR_SOUND,
		bits_SOUND_DANGER,
		"AssassinHunt"
	},
};

//=========================================================
// Jumping Schedules
//=========================================================
Task_t tlAssassinJump[] =
{
	{ TASK_STOP_MOVING, (float)0 },
	{ TASK_PLAY_SEQUENCE, (float)ACT_HOP },
	{ TASK_SET_SCHEDULE, (float)SCHED_ASSASSIN_JUMP_ATTACK },
};

Schedule_t slAssassinJump[] =
{
	{
		tlAssassinJump,
		0, 
		0, 
		"AssassinJump"
	},
};

//=========================================================
// repel 
//=========================================================
Task_t tlAssassinJumpAttack[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_ASSASSIN_JUMP_LAND },
	// { TASK_SET_ACTIVITY, (float)ACT_FLY },
	{ TASK_FALL_TO_GROUND, (float)0 },
};

Schedule_t slAssassinJumpAttack[] =
{
	{
		tlAssassinJumpAttack,
		0, 
		0,
		"AssassinJumpAttack"
	},
};

//=========================================================
// repel 
//=========================================================
Task_t	tlAssassinJumpLand[] =
{
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_ASSASSIN_EXPOSED	},
	// { TASK_SET_FAIL_SCHEDULE, (float)SCHED_MELEE_ATTACK1	},
	{ TASK_SET_ACTIVITY, (float)ACT_IDLE },
	{ TASK_REMEMBER, (float)bits_MEMORY_BADJUMP },
	{ TASK_FIND_NODE_COVER_FROM_ENEMY, (float)0 },
	{ TASK_RUN_PATH, (float)0 },
	{ TASK_FORGET, (float)bits_MEMORY_BADJUMP },
	{ TASK_WAIT_FOR_MOVEMENT, (float)0 },
	{ TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
	{ TASK_FACE_ENEMY, (float)0 },
	{ TASK_SET_FAIL_SCHEDULE, (float)SCHED_RANGE_ATTACK1 },
};

Schedule_t slAssassinJumpLand[] =
{
	{
		tlAssassinJumpLand,
		0,
		0,
		"AssassinJumpLand"
	},
};

DEFINE_CUSTOM_SCHEDULES( CHAssassin )
{
	slAssassinFail,
	slAssassinExposed,
	slAssassinTakeCoverFromEnemy,
	slAssassinTakeCoverFromEnemy2,
	slAssassinTakeCoverFromBestSound,
	slAssassinHide,
	slAssassinHunt,
	slAssassinJump,
	slAssassinJumpAttack,
	slAssassinJumpLand,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHAssassin, CFollowingMonster )

//=========================================================
// CheckMeleeAttack1 - jump like crazy if the enemy gets too close. 
//=========================================================
bool CHAssassin::CheckMeleeAttack1( float flDot, float flDist )
{
	if( m_flNextJump < gpGlobals->time && ( flDist <= 128.0f || HasMemory( bits_MEMORY_BADJUMP ) ) && m_hEnemy != 0 )
	{
		TraceResult tr;

		Vector vecDest = pev->origin + Vector( RANDOM_FLOAT( -64, 64), RANDOM_FLOAT( -64, 64 ), HASSASSIN_JUMP_HEIGHT );

		UTIL_TraceHull( pev->origin + Vector( 0, 0, 36 ), vecDest + Vector( 0, 0, 36 ), dont_ignore_monsters, human_hull, ENT( pev ), &tr );

		if( tr.fStartSolid || tr.flFraction < 1.0f )
		{
			return false;
		}

		m_vecJumpVelocity = ( vecDest - pev->origin ) * JumpSpeedFactor();

		return true;
	}
	return false;
}

bool CHAssassin::CheckMeleeAttack2( float flDot, float flDist )
{
	if (m_hasMeleeAttack2)
	{
		return CFollowingMonster::CheckMeleeAttack2(flDot, flDist);
	}
	return false;
}

//=========================================================
// CheckRangeAttack1  - drop a cap in their ass
//
//=========================================================
bool CHAssassin::CheckRangeAttack1( float flDot, float flDist )
{
	if( !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDist > 64 && flDist <= 2048 /* && flDot >= 0.5 */ && NoFriendlyFire() )
	{
		TraceResult tr;

		Vector vecSrc = GetGunPosition();

		// verify that a bullet fired from the gun will hit the enemy before the world.
		UTIL_TraceLine( vecSrc, m_hEnemy->BodyTarget( vecSrc ), dont_ignore_monsters, ENT( pev ), &tr );

		if( tr.flFraction == 1 || tr.pHit == m_hEnemy->edict() )
		{
			return true;
		}
	}
	return false;
}

//=========================================================
// CheckRangeAttack2 - toss grenade is enemy gets in the way and is too close. 
//=========================================================
bool CHAssassin::CheckRangeAttack2( float flDot, float flDist )
{
	m_fThrowGrenade = false;
	if( !FBitSet( m_hEnemy->pev->flags, FL_ONGROUND ) )
	{
		// don't throw grenades at anything that isn't on the ground!
		return false;
	}

	// don't get grenade happy unless the player starts to piss you off
	if( m_iFrustration <= 2 )
		return false;

	if( m_flNextGrenadeCheck < gpGlobals->time && !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDist <= 512 /* && flDot >= 0.5 */ /* && NoFriendlyFire() */ )
	{
		Vector vecTarget = m_vecEnemyLKP;
		if (AllyMonsterInRange( vecTarget, 256 ))
		{
			m_flNextGrenadeCheck = gpGlobals->time + 1.0f;
			return m_fThrowGrenade;
		}

		// Originally assassins didn't have this check.
		if( ( vecTarget - pev->origin ).IsLength2DLessThanOrEqual(128.0f) )
		{
			m_flNextGrenadeCheck = gpGlobals->time + 0.5f;
			return m_fThrowGrenade;
		}

		Vector vecToss = VecCheckThrow( pev, GetGunPosition(), m_hEnemy->Center(), flDist, 0.5 ); // use dist as speed to get there in 1 second

		if( vecToss != g_vecZero )
		{
			m_vecTossVelocity = vecToss;

			// throw a hand grenade
			m_fThrowGrenade = true;

			return true;
		}
	}

	return false;
}

//=========================================================
// RunAI
//=========================================================
void CHAssassin::RunAI()
{
	CFollowingMonster::RunAI();

	if( m_Activity == ACT_RUN )
	{
		static int iStep = 0;
		iStep = !iStep;
		if( iStep )
		{
			EmitSoundScript(footstepSoundScript);
		}
	}
	else if (m_Activity == ACT_WALK)
	{
		if (m_nextWalkFootstep <= gpGlobals->time)
		{
			EmitSoundScript(footstepSoundScript);
			m_nextWalkFootstep = gpGlobals->time + 0.58f;
		}
	}
}

//=========================================================
// StartTask
//=========================================================
void CHAssassin::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_RANGE_ATTACK2:
		if( !m_fThrowGrenade )
		{
			TaskComplete();
		}
		else
		{
			CFollowingMonster::StartTask( pTask );
		}
		break;
	default:
		CFollowingMonster::StartTask( pTask );
		break;
	}
}

//=========================================================
// GetSchedule - Decides which type of schedule best suits
// the monster's current state and conditions. Then calls
// monster's member function to get a pointer to a schedule
// of the proper type.
//=========================================================
Schedule_t *CHAssassin::GetSchedule()
{
	switch( m_MonsterState )
	{
	case MONSTERSTATE_IDLE:
	case MONSTERSTATE_ALERT:
	case MONSTERSTATE_HUNT:
		{
			if (pev->movetype == MOVETYPE_TOSS && FBitSet(pev->flags, FL_ONGROUND))
			{
				pev->movetype = MOVETYPE_STEP;
			}
			if (ShouldCoverFromDanger())
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );

			Schedule_t* reloadSched = GetIdleReloadSchedule();
			if (reloadSched)
				return reloadSched;

			Schedule_t* utilitySchedule = GetUtilitySchedule();
			if (utilitySchedule)
				return utilitySchedule;
		}
		break;
	case MONSTERSTATE_COMBAT:
		{
			// dead enemy
			if( HasConditions( bits_COND_ENEMY_DEAD|bits_COND_ENEMY_LOST ) )
			{
				// call base class, all code to handle dead enemies is centralized there.
				return CFollowingMonster::GetSchedule();
			}

			// flying?
			if( pev->movetype == MOVETYPE_TOSS )
			{
				if( pev->flags & FL_ONGROUND )
				{
					// ALERT( at_console, "landed\n" );
					// just landed
					pev->movetype = MOVETYPE_STEP;
					return GetScheduleOfType ( SCHED_ASSASSIN_JUMP_LAND );
				}
				else
				{
					// ALERT( at_console, "jump\n" );
					// jump or jump/shoot
					if( m_MonsterState == MONSTERSTATE_COMBAT )
						return GetScheduleOfType( SCHED_ASSASSIN_JUMP );
					else
						return GetScheduleOfType( SCHED_ASSASSIN_JUMP_ATTACK );
				}
			}

			if( HasConditions( bits_COND_HEAR_SOUND ) )
			{
				CSound *pSound = PBestSound();

				ASSERT( pSound != NULL );
				if( pSound && ( pSound->m_iType & bits_SOUND_DANGER ) )
				{
					return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
				}
			}

			if( HasConditions( bits_COND_LIGHT_DAMAGE ) )
			{
				m_iFrustration++;
			}
			if( HasConditions( bits_COND_HEAVY_DAMAGE ) )
			{
				m_iFrustration++;
			}

			if (HasConditions(bits_COND_NO_AMMO_LOADED))
				return GetScheduleOfType(SCHED_RELOAD);

			Schedule_t* regenSchedule = GetRegenerationSchedule();
			if (regenSchedule)
				return regenSchedule;

			if (m_hasMeleeAttack2 && HasConditions( bits_COND_CAN_MELEE_ATTACK2 ))
			{
				return GetScheduleOfType( SCHED_MELEE_ATTACK2 );
			}

			// jump player!
			if( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
			{
				// ALERT( at_console, "melee attack 1\n" );
				return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
			}

			// throw grenade
			if( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) )
			{
				// ALERT( at_console, "range attack 2\n");
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			}

			// spotted
			if( HasConditions( bits_COND_SEE_ENEMY ) && HasConditions( bits_COND_ENEMY_FACING_ME ) )
			{
				// ALERT( at_console, "exposed\n" );
				m_iFrustration++;
				return GetScheduleOfType( SCHED_ASSASSIN_EXPOSED );
			}

			// can attack
			if( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
			{
				// ALERT( at_console, "range attack 1\n" );
				m_iFrustration = 0;
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			}

			if( HasConditions( bits_COND_SEE_ENEMY ) && !FacingIdeal() )
			{
				// ALERT( at_console, "face\n" );
				return GetScheduleOfType( SCHED_COMBAT_FACE );
			}

			// new enemy
			if( HasConditions( bits_COND_NEW_ENEMY ) )
			{
				// ALERT( at_console, "take cover\n" );
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
			}

			// ALERT( at_console, "stand\n" );
			if (!HasConditions(bits_COND_ENEMY_TOOFAR))
				return GetScheduleOfType( SCHED_ALERT_STAND );
			else
				return GetScheduleOfType( SCHED_CHASE_ENEMY );
		}
		break;
	default:
		break;
	}

	return CFollowingMonster::GetSchedule();
}

//=========================================================
//=========================================================
Schedule_t *CHAssassin::GetScheduleOfType( int Type ) 
{
	// ALERT( at_console, "%d\n", m_iFrustration );
	switch( Type )
	{
	case SCHED_TAKE_COVER_FROM_ENEMY:
		if( pev->health > 30 )
			return slAssassinTakeCoverFromEnemy;
		else
			return slAssassinTakeCoverFromEnemy2;
	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
		return slAssassinTakeCoverFromBestSound;
	case SCHED_ASSASSIN_EXPOSED:
		return slAssassinExposed;
	case SCHED_FAIL:
		if( m_MonsterState == MONSTERSTATE_COMBAT )
			return slAssassinFail;
		break;
	case SCHED_ALERT_STAND:
		if( m_MonsterState == MONSTERSTATE_COMBAT )
			return slAssassinHide;
		break;
	case SCHED_CHASE_ENEMY:
		return slAssassinHunt;
	case SCHED_MELEE_ATTACK1:
		if( pev->flags & FL_ONGROUND )
		{
			if( m_flNextJump > gpGlobals->time )
			{
				// can't jump yet, go ahead and fail
				return slAssassinFail;
			}
			else
			{
				return slAssassinJump;
			}
		}
		else
		{
			return slAssassinJumpAttack;
		}
	case SCHED_ASSASSIN_JUMP:
	case SCHED_ASSASSIN_JUMP_ATTACK:
		return slAssassinJumpAttack;
	case SCHED_ASSASSIN_JUMP_LAND:
		return slAssassinJumpLand;
	}

	return CFollowingMonster::GetScheduleOfType( Type );
}

class CDeadHAssassin : public CDeadMonster
{
public:
	void Spawn() override;
	const char* DefaultModel() override { return "models/hassassin.mdl"; }
	int	DefaultClassify() override
	{
		if (g_modFeatures.blackops_classify)
			return CLASS_HUMAN_BLACKOPS;
		return CLASS_HUMAN_MILITARY;
	}
	const char* getPos(int pos) const override;
	static const char *m_szPoses[3];
};

const char *CDeadHAssassin::m_szPoses[] = { "death_during_run", "die_backwards", "die_simple" };

const char* CDeadHAssassin::getPos(int pos) const
{
	return m_szPoses[pos % ARRAYSIZE(m_szPoses)];
}

LINK_ENTITY_TO_CLASS( monster_human_assassin_dead, CDeadHAssassin )

void CDeadHAssassin::Spawn()
{
	SpawnHelper();
	MonsterInitDead();
	pev->frame = 255;
}
