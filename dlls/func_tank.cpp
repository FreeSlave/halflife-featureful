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
#include "effects.h"
#include "weapons.h"
#include "explode.h"

#include "monsters.h"
#include "player.h"
#include "common_soundscripts.h"

#define SF_TANK_ACTIVE			0x0001
#define SF_TANK_PLAYER			0x0002
#define SF_TANK_HUMANS			0x0004
#define SF_TANK_ALIENS			0x0008
#define SF_TANK_LINEOFSIGHT		0x0010
#define SF_TANK_CANCONTROL		0x0020
#define SF_TANK_LASERSPOT		0x0040 //LRC
#define SF_TANK_MATCHTARGET		0x0080 //LRC
#define SF_TANK_SMOKE_ON_EMPTY	0x0100
#define SF_TANK_SMOKE_IN_ORIGIN	0x0200

#define SF_TANK_SOUNDON			0x8000
#define SF_TANK_SEQFIRE			0x10000 //LRC - a TankSequence is telling me to fire


enum TANKBULLET
{
	TANK_BULLET_NONE = 0,
	TANK_BULLET_9MM = 1,
	TANK_BULLET_MP5 = 2,
	TANK_BULLET_12MM = 3
};

class CFuncTank;

class CFuncTankControls : public CBaseEntity
{
public:
	int ObjectCaps() override;
	void Spawn() override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void UpdateOnRemove() override;

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	bool OnControls(entvars_t* pevTest) override;
	void CheckAnyTanksLeft(CFuncTank* pBesidesMe);
	void ReleaseTanks();
	void ReleaseController();

	bool m_active;
	Vector m_vecControllerUsePos;
	CBasePlayer* m_pController;
};

#define SF_TSEQ_DUMPPLAYER	1
#define SF_TSEQ_REPEATABLE	2

#define TSEQ_UNTIL_NONE		0
#define TSEQ_UNTIL_FACING	1
#define TSEQ_UNTIL_DEATH	2

#define TSEQ_TURN_NO		0
#define TSEQ_TURN_ANGLE		1
#define TSEQ_TURN_FACE		2
#define TSEQ_TURN_ENEMY		3

#define TSEQ_SHOOT_NO		0
#define TSEQ_SHOOT_ONCE		1
#define TSEQ_SHOOT_ALWAYS	2
#define TSEQ_SHOOT_FACING	3

#define TSEQ_FLAG_NOCHANGE	0
#define TSEQ_FLAG_ON		1
#define TSEQ_FLAG_OFF		2
#define TSEQ_FLAG_TOGGLE	3

class CTankSequence : public CBaseEntity
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void EXPORT EndThink();
	void EXPORT TimeOutThink();
	void KeyValue( KeyValueData *pkvd ) override;
	CFuncTank* GetTank() { return m_hTank.Entity<CFuncTank>(); }
	int	ObjectCaps() override;

	void StopSequence();
	void FacingNotify();
	void DeadEnemyNotify();

	int	Save( CSave &save ) override;
	int	Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	string_t m_iszEntity;
	string_t m_iszEnemy;
	int m_iUntil;
	float m_fDuration;
	int m_iTurn;
	int m_iShoot;
	int m_iActive;
	int m_iControllable;
	int m_iLaserSpot;
	EHANDLE m_hTank; // the sequence can only control one tank at a time, for the moment
};

//			Custom damage
//			env_laser (duration is 0.5 rate of fire)
//			rockets
//			explosion?

class CFuncTank : public CBaseEntity
{
public:
	void Spawn() override;
	void Precache() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void Think() override;
	virtual void TankSpecialThink() {}
	void UpdateFireLast();
	void UpdateNextAttack();
	void TrackTarget();

	CBaseEntity* BestVisibleEnemy();
	int IRelationship( CBaseEntity* pTarget ) override;
	int DefaultClassify() override { return m_iTankClass; }

	void TryFire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker = nullptr );
	void FireBarrels(bool controlledOrScripted, const Vector &forward, CBaseEntity *pAttacker = nullptr);
	void ResetBarrelsTimers();
	virtual void Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker );
	virtual Vector UpdateTargetPosition( CBaseEntity *pTarget )
	{
		return pTarget->BodyTarget( pev->origin );
	}

	void StartRotSound();
	void StopRotSound();

	// Bmodels don't go across transitions
	int ObjectCaps() override { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	inline bool IsActive() { return (pev->spawnflags & SF_TANK_ACTIVE); }
	inline void TankActivate() { pev->spawnflags |= SF_TANK_ACTIVE; pev->nextthink = pev->ltime + 0.1f; m_fireLast = 0; }
	inline void TankDeactivate() { pev->spawnflags &= ~SF_TANK_ACTIVE; m_fireLast = 0; StopRotSound(); }
	inline bool CanFire() { return (gpGlobals->time - m_lastSightTime) < m_persist; }
	bool InRange( float range );

	void		TankTrace( const Vector &vecStart, const Vector &vecForward, const Vector &vecSpread, TraceResult &tr );

	Vector		BarrelPosition()
	{
		Vector forward, right, up;
		UTIL_MakeVectorsPrivate( pev->angles, forward, right, up );
		return pev->origin + (forward * m_barrelPos.x) + (right * m_barrelPos.y) + (up * m_barrelPos.z);
	}

	void		AdjustAnglesForBarrel( Vector &angles, float distance );

	int	Save( CSave &save ) override;
	int	Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];

	bool StartControl(CBasePlayer* pController, CFuncTankControls* pControls);
	void StopControl(CFuncTankControls* pControls);

	CFuncTankControls* m_pControls; //LRC - tankcontrols is used as a go-between.

	virtual void StopFire() {}

	inline bool HaveBullets() { return m_bulletCount != 0; }
	void RemoveBullet();
	void OnEmptyGun();

	void UpdateOnRemove() override;

	void StartSequence( CTankSequence *pSequence);
	void StopSequence();

	CTankSequence *m_pSequence; //LRC - if set, then this is the sequence the tank is currently performing
	EHANDLE m_hSequenceEnemy; //LRC - the entity that our sequence wants us to attack
	CLaserSpot*  m_pSpot;		// Laser spot entity

	//LRC - unprotected these, so that TankSequence can look at them
	float		m_maxRange;		// Max range to aim/track
	float		m_fireLast;		// Last time I fired
	float		m_fireRate;		// How many rounds/second

protected:
	float		m_flNextAttack;

	float		m_yawCenter;	// "Center" yaw
	float		m_yawRate;		// Max turn rate to track targets
	float		m_yawRange;		// Range of turning motion (one-sided: 30 is +/- 30 degress from center)
								// Zero is full rotation
	float		m_yawTolerance;	// Tolerance angle

	float		m_pitchCenter;	// "Center" pitch
	float		m_pitchRate;	// Max turn rate on pitch
	float		m_pitchRange;	// Range of pitch motion as above
	float		m_pitchTolerance;	// Tolerance angle

	float		m_lastSightTime;// Last time I saw target
	float		m_persist;		// Persistence of firing (how long do I shoot when I can't see)
	float		m_minRange;		// Minimum range to aim/track

	Vector		m_barrelPos;	// Length of the freakin barrel
	float		m_spriteScale;	// Scale of any sprites we shoot
	string_t	m_iszSpriteSmoke;
	string_t	m_iszSpriteFlash;
	TANKBULLET	m_bulletType;	// Bullet type
	int			m_iBulletDamage; // 0 means use Bullet type's default damage
	
	Vector		m_sightOrigin;	// Last sight of target
	int			m_spread;		// firing spread
	string_t	m_iszMaster;	// Master entity (game_team_master or multisource)
	string_t	m_iszFireMaster;//LRC - Fire-Master entity (prevents firing when inactive)
	int			m_bulletCount;	// Bullet count left. Negative means infinite.
	float		m_flEmptySoundTime;
	short		m_smokeRenderMode;

	int			m_iTankClass;	// Behave As
	int			m_iPlayerWeaponVolume;

	void UpdateSpot();

	CPointEntity* m_pFireProxy; //LRC - locus position for custom shots
	string_t m_iszLocusFire;

	CBaseEntity* BarrelFireProxy();
	void UpdateBarrelFireProxyPosition();

	string_t m_extraBarrelsName;

	float m_checkOriginTime;
	bool m_originIsInWorldBrush;

	void UpdateOriginCheck();
};

TYPEDESCRIPTION	CFuncTank::m_SaveData[] =
{
	DEFINE_FIELD( CFuncTank, m_yawCenter, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_yawRate, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_yawRange, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_yawTolerance, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_pitchCenter, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_pitchRate, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_pitchRange, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_pitchTolerance, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_fireLast, FIELD_TIME ),
	DEFINE_FIELD( CFuncTank, m_fireRate, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_lastSightTime, FIELD_TIME ),
	DEFINE_FIELD( CFuncTank, m_persist, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_minRange, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_maxRange, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_barrelPos, FIELD_VECTOR ),
	DEFINE_FIELD( CFuncTank, m_spriteScale, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTank, m_iszSpriteSmoke, FIELD_STRING ),
	DEFINE_FIELD( CFuncTank, m_iszSpriteFlash, FIELD_STRING ),
	DEFINE_FIELD( CFuncTank, m_bulletType, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_sightOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( CFuncTank, m_spread, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_pControls, FIELD_CLASSPTR ), //LRC
	DEFINE_FIELD( CFuncTank, m_flNextAttack, FIELD_TIME ),
	DEFINE_FIELD( CFuncTank, m_iBulletDamage, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_iszMaster, FIELD_STRING ),
	DEFINE_FIELD( CFuncTank, m_iszFireMaster, FIELD_STRING ), //LRC
	DEFINE_FIELD( CFuncTank, m_bulletCount, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_pSequence, FIELD_CLASSPTR ), //LRC
	DEFINE_FIELD( CFuncTank, m_hSequenceEnemy, FIELD_EHANDLE ), //LRC
	DEFINE_FIELD( CFuncTank, m_pSpot, FIELD_CLASSPTR ), //LRC
	DEFINE_FIELD( CFuncTank, m_smokeRenderMode, FIELD_SHORT ),
	DEFINE_FIELD( CFuncTank, m_iTankClass, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_iPlayerWeaponVolume, FIELD_INTEGER ),
	DEFINE_FIELD( CFuncTank, m_pFireProxy, FIELD_CLASSPTR ),
	DEFINE_FIELD( CFuncTank, m_iszLocusFire, FIELD_STRING ),
	DEFINE_FIELD( CFuncTank, m_extraBarrelsName, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CFuncTank, CBaseEntity )

static Vector gTankSpread[] =
{
	Vector( 0, 0, 0 ),		// perfect
	Vector( 0.025, 0.025, 0.025 ),	// small cone
	Vector( 0.05, 0.05, 0.05 ),  // medium cone
	Vector( 0.1, 0.1, 0.1 ),	// large cone
	Vector( 0.25, 0.25, 0.25 ),	// extra-large cone
};

#define MAX_FIRING_SPREADS ARRAYSIZE( gTankSpread )

static CFuncTank* GetFuncTankPointer(CBaseEntity* pEntity)
{
	if (!pEntity)
		return nullptr;
	if (FClassnameIs(pEntity->pev, "func_tank") || FClassnameIs(pEntity->pev, "func_tanklaser") ||
		FClassnameIs(pEntity->pev, "func_tankmortar") || FClassnameIs(pEntity->pev, "func_tankrocket") ||
		FClassnameIs(pEntity->pev, "func_tank_of") || FClassnameIs(pEntity->pev, "func_tanklaser_of") ||
		FClassnameIs(pEntity->pev, "func_tankmortar_of") || FClassnameIs(pEntity->pev, "func_tankrocket_of"))
	{
		return (CFuncTank*)pEntity;
	}
	return nullptr;
}

void CFuncTank::Spawn()
{
	Precache();

	pev->movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	pev->solid = SOLID_BSP;
	SET_MODEL( ENT( pev ), STRING( pev->model ) );

	m_yawCenter = pev->angles.y;
	m_pitchCenter = pev->angles.x;

	if( IsActive() )
		pev->nextthink = pev->ltime + 1.0f;

	m_sightOrigin = BarrelPosition(); // Point at the end of the barrel

	if( m_fireRate <= 0 )
		m_fireRate = 1;
	if( m_spread > (int)MAX_FIRING_SPREADS )
		m_spread = 0;

	pev->oldorigin = pev->origin;
	
	if (!m_bulletCount) {
		m_bulletCount = -1;
	}
}

void CFuncTank::Precache()
{
	if( m_iszSpriteSmoke )
		PRECACHE_MODEL( STRING( m_iszSpriteSmoke ) );

	if( m_iszSpriteFlash )
		PRECACHE_MODEL( STRING( m_iszSpriteFlash ) );

	if( pev->noise )
		PRECACHE_SOUND( STRING( pev->noise ) );

	RegisterAndPrecacheSoundScript(Items::weaponEmptySoundScript);
}

void CFuncTank::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "yawrate" ) )
	{
		m_yawRate = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "yawrange" ) )
	{
		m_yawRange = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "yawtolerance" ) )
	{
		m_yawTolerance = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchrange" ) )
	{
		m_pitchRange = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchrate" ) )
	{
		m_pitchRate = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "pitchtolerance" ) )
	{
		m_pitchTolerance = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "firerate" ) )
	{
		m_fireRate = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "barrel" ) )
	{
		m_barrelPos.x = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "barrely" ) )
	{
		m_barrelPos.y = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "barrelz" ) )
	{
		m_barrelPos.z = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "spritescale" ) )
	{
		m_spriteScale = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "spritesmoke" ) )
	{
		m_iszSpriteSmoke = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "spriteflash" ) )
	{
		m_iszSpriteFlash = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "rotatesound" ) )
	{
		pev->noise = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "persistence" ) )
	{
		m_persist = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "bullet" ) )
	{
		m_bulletType = (TANKBULLET)atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "bullet_damage" ) )
	{
		m_iBulletDamage = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq(pkvd->szKeyName, "firespread" ) )
	{
		m_spread = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "minRange" ) )
	{
		m_minRange = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "maxRange" ) )
	{
		m_maxRange = atof( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "bulletCount" ) )
	{
		m_bulletCount = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "master" ) )
	{
		m_iszMaster = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "firemaster"))
	{
		m_iszFireMaster = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if( FStrEq( pkvd->szKeyName, "smokerendermode" ) )
	{
		m_smokeRenderMode = (short)atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iClass"))
	{
		m_iTankClass = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszLocusFire"))
	{
		m_iszLocusFire = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "extra_barrels"))
	{
		m_extraBarrelsName = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "player_weapon_volume"))
	{
		m_iPlayerWeaponVolume = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

bool CFuncTank::StartControl(CBasePlayer* pController, CFuncTankControls* pControls)
{
	// we're already being controlled or playing a sequence
	if( m_pControls != nullptr || m_pSequence != nullptr )
		return false;

	// Team only or disabled?
	if( m_iszMaster )
	{
		if( !UTIL_IsMasterTriggered( m_iszMaster, pController ) )
			return false;
	}

	if (m_pSpot)
		m_pSpot->Revive();

	m_pControls = pControls;

	pev->nextthink = pev->ltime + 0.1f;
	return true;
}

void CFuncTank::StopControl(CFuncTankControls* pControls)
{
	StopFire();

	//LRC- various commands moved from here to FuncTankControls
	if (!m_pControls || m_pControls != pControls)
	{
		//ALERT(at_debug,"StopControl failed, not in use\n");
		return;
	}

	if (m_pSpot)
		m_pSpot->pev->effects |= EF_NODRAW;

	StopRotSound();

	pev->nextthink = 0;
	m_pControls = nullptr;

	if( IsActive() )
		pev->nextthink = pev->ltime + 1.0f;
}

void CFuncTank::UpdateSpot()
{
	if ( pev->spawnflags & SF_TANK_LASERSPOT )
	{
		if (!m_pSpot && !FBitSet(pev->flags, FL_KILLME))
		{
			m_pSpot = CLaserSpot::CreateSpot();
		}

		if (!m_pSpot)
			return;

		Vector vecAiming;
		UTIL_MakeVectorsPrivate( pev->angles, vecAiming, NULL, NULL );
		Vector vecSrc = BarrelPosition();

		TraceResult tr;
		UTIL_TraceLine ( vecSrc, vecSrc + vecAiming * 8192, dont_ignore_monsters, ENT(pev), &tr );

		UTIL_SetOrigin( m_pSpot->pev, tr.vecEndPos );
	}
}

CBaseEntity* CFuncTank::BarrelFireProxy()
{
	if (!m_pFireProxy)
	{
		m_pFireProxy = GetClassPtr((CPointEntity*)NULL);
		m_pFireProxy->pev->classname = MAKE_STRING("info_target");
		UpdateBarrelFireProxyPosition();
	}
	return m_pFireProxy;
}

void CFuncTank::UpdateBarrelFireProxyPosition()
{
	if (m_pFireProxy)
	{
		m_pFireProxy->pev->origin = BarrelPosition();
		UTIL_MakeVectorsPrivate(pev->angles, m_pFireProxy->pev->velocity, NULL, NULL);
	}
}

void CFuncTank::UpdateOnRemove()
{
	CFuncTankControls* pTankControls = m_pControls;
	StopControl(m_pControls);
	if (pTankControls)
	{
		pTankControls->CheckAnyTanksLeft(this);
	}
	CBaseEntity::UpdateOnRemove();
	UTIL_RemoveAndClean(m_pSpot);
	if (m_pFireProxy) {
		m_pFireProxy->SetThink(&CBaseEntity::SUB_Remove);
		m_pFireProxy->pev->nextthink = gpGlobals->time + 0.1f;
		m_pFireProxy = NULL;
	}
}

void CFuncTank::RemoveBullet()
{
	if (m_bulletCount > 0) {
		m_bulletCount--;
		if (!m_bulletCount) {
			if (pev->spawnflags & SF_TANK_SMOKE_ON_EMPTY) {
				Vector pos = (pev->spawnflags & SF_TANK_SMOKE_IN_ORIGIN) ? pev->origin : BarrelPosition();
				MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
					WRITE_BYTE( TE_SMOKE );
					WRITE_VECTOR( pos );
					WRITE_SHORT( g_sModelIndexSmoke );
					WRITE_BYTE( 20 ); // scale * 10
					WRITE_BYTE( 5 ); // framerate
				MESSAGE_END();
			}
		}
	}
}

void CFuncTank::OnEmptyGun()
{
	if (m_flEmptySoundTime < gpGlobals->time) {
		EmitSoundScript(Items::weaponEmptySoundScript);
		m_flEmptySoundTime = gpGlobals->time + 0.5;
	}
}

////////////// END NEW STUFF //////////////

void CFuncTank::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pev->spawnflags & SF_TANK_CANCONTROL )
	{
		// player controlled turret
		if( !pActivator || !pActivator->IsPlayer())
		{
			ALERT(at_warning, "Triggering a controllable %s with non-player activator. Probably a mapping error?\n", STRING(pev->classname));
			return;
		}
	}
	else
	{
		if( !ShouldToggle( useType, IsActive() ) )
			return;

		if( IsActive() )
		{
			TankDeactivate();
			if (m_pSpot)
				m_pSpot->pev->effects |= EF_NODRAW;
		}
		else
		{
			TankActivate();
			if (m_pSpot)
				m_pSpot->Revive();
		}
	}
}

void CFuncTank::UpdateOriginCheck()
{
	if (m_checkOriginTime < gpGlobals->time)
	{
		m_checkOriginTime = gpGlobals->time + 2.0f;
		m_originIsInWorldBrush = UTIL_PointContents(pev->origin) == CONTENTS_SOLID;
	}
}

CBaseEntity *CFuncTank:: BestVisibleEnemy ()
{
	// PVS check won't work if origin is in world
	if (m_iTankClass == 0)
	{
		UpdateOriginCheck();
		if (!m_originIsInWorldBrush)
		{
			edict_t *pPlayer = FIND_CLIENT_IN_PVS( edict() );
			return FNullEnt(pPlayer) ? NULL : CBaseEntity::Instance(pPlayer);
		}
	}

	CBaseEntity	*pReturn = NULL;
	int			iNearest;
	int			iDist;
	int			iBestRelationship;
	int			iLookDist = m_maxRange?m_maxRange:512; //thanks to Waldo for this.

	iNearest = 8192;// so first visible entity will become the closest.
	iBestRelationship = R_DL;

	CBaseEntity *pList[100];

	Vector delta = Vector( iLookDist, iLookDist, iLookDist );

	// Find only monsters/clients in box, NOT limited to PVS
	int count = UTIL_EntitiesInBox( pList, 100, pev->origin - delta, pev->origin + delta, FL_CLIENT|FL_MONSTER );
	int i;

	for (i = 0; i < count; i++ )
	{
		const int iRelationship = IRelationship( pList[i] );
		if ( pList[i]->IsFullyAlive() )
		{
			if ( iRelationship > iBestRelationship )
			{
				// this entity is disliked MORE than the entity that we
				// currently think is the best visible enemy. No need to do
				// a distance check, just get mad at this one for now.
				iBestRelationship = IRelationship ( pList[i] );
				iNearest = ( pList[i]->pev->origin - pev->origin ).Length();
				pReturn = pList[i];
			}
			else if ( iRelationship == iBestRelationship )
			{
				// this entity is disliked just as much as the entity that
				// we currently think is the best visible enemy, so we only
				// get mad at it if it is closer.
				iDist = ( pList[i]->pev->origin - pev->origin ).Length();

				if ( iDist <= iNearest )
				{
					iNearest = iDist;
					//these are guaranteed to be the same! iBestRelationship = IRelationship ( pList[i] );
					pReturn = pList[i];
				}
			}
		}
	}

//	if (pReturn)
//		ALERT(at_debug, "Tank's best enemy is %s\n", STRING(pReturn->pev->classname));
//	else
//		ALERT(at_debug, "Tank has no best enemy\n");
	return pReturn;
}

int	CFuncTank::IRelationship( CBaseEntity* pTarget )
{
	if (m_iTankClass == 0)
	{
		if (pTarget && pTarget->IsPlayer())
			return R_HT;
		else
			return R_NO;
	}
	return CBaseMonster::IDefaultRelationship(Classify(), pTarget->Classify());
}

bool CFuncTank::InRange( float range )
{
	if( range < m_minRange )
		return false;
	if( m_maxRange > 0 && range > m_maxRange )
		return false;

	return true;
}

//LRC
void CFuncTank::StartSequence(CTankSequence *pSequence)
{
	m_pSequence = pSequence;
	pev->nextthink = pev->ltime + 0.1f;
}

//LRC
void CFuncTank::StopSequence()
{
	StopRotSound();
	pev->nextthink = 0;
	pev->avelocity = g_vecZero;
	m_pSequence = NULL;
	m_hSequenceEnemy = 0;
}

void CFuncTank::Think()
{
	TankSpecialThink();
	pev->avelocity = g_vecZero;

	TrackTarget();

	if( std::fabs( pev->avelocity.x ) > 1 || std::fabs( pev->avelocity.y ) > 1 )
		StartRotSound();
	else
		StopRotSound();
}

void CFuncTank::UpdateFireLast()
{
	m_fireLast = gpGlobals->time - (1.0f / m_fireRate) - 0.01f;
}

void CFuncTank::UpdateNextAttack()
{
	m_flNextAttack = gpGlobals->time + (1.0f / m_fireRate);
}

void CFuncTank::TrackTarget()
{
	TraceResult tr;
	bool updateTime = false;
	Vector angles, direction, targetPosition, barrelEnd;
	CBaseEntity* pTarget = nullptr;
	CBasePlayer* pController = nullptr;

	UpdateBarrelFireProxyPosition();

	// Get a position to aim for
	if (m_pSequence)
	{
		UpdateSpot();
		pev->nextthink = pev->ltime + 0.05f;

		if (m_pSequence->m_iTurn == TSEQ_TURN_ENEMY)
		{
			CBaseEntity* pSequenceEnemy = m_hSequenceEnemy;
			CBaseMonster *pMonst = pSequenceEnemy ? pSequenceEnemy->MyMonsterPointer() : nullptr;
			if (!pSequenceEnemy || (pMonst && !pMonst->IsFullyAlive()))
				m_pSequence->DeadEnemyNotify();

			// Work out what angle we need to face to look at the enemy
			if (pSequenceEnemy)
			{
				targetPosition = pSequenceEnemy->pev->origin + pSequenceEnemy->pev->view_ofs;
				direction = targetPosition - pev->origin;
				angles = UTIL_VecToAngles( direction );
				AdjustAnglesForBarrel( angles, direction.Length() );
			}
		}
		else if (m_pSequence->m_iTurn == TSEQ_TURN_ANGLE)
		{
			angles = m_pSequence->pev->angles;
		}
		else if (m_pSequence->m_iTurn == TSEQ_TURN_FACE)
		{
			// Work out what angle we need to face to look at the sequence
			direction = m_pSequence->pev->origin - pev->origin;
			angles = UTIL_VecToAngles( direction );
			AdjustAnglesForBarrel( angles, direction.Length() );
		}
	}
	else if (m_pControls && m_pControls->m_pController)
	{
		UpdateSpot();
		pController = m_pControls->m_pController;

		pev->nextthink = pev->ltime + 0.05f;

		// LRC- changed here to allow "match target" as well as "match angles" mode.
		if (pev->spawnflags & SF_TANK_MATCHTARGET)
		{
			// "Match target" mode:
			// first, get the player's angles
			angles = pController->pev->v_angle;
			// Work out what point the player is looking at
			UTIL_MakeVectorsPrivate(angles, direction,NULL,NULL);

			targetPosition = pController->EyePosition() + direction * 1000;

			edict_t *ownerTemp = pev->owner; //LRC store the owner, so we can put it back after the check
			pev->owner = pController->edict(); //LRC when doing the matchtarget check, don't hit the player or the tank.

			UTIL_TraceLine(
				pController->EyePosition(),
				targetPosition,
				missile, //the opposite of ignore_monsters: target them if we go anywhere near!
				ignore_glass,
				edict(), &tr
				);

			pev->owner = ownerTemp; //LRC put the owner back

			// Work out what angle we need to face to look at that point
			direction = tr.vecEndPos - pev->origin;
			angles = UTIL_VecToAngles( direction );
			targetPosition = tr.vecEndPos;

			AdjustAnglesForBarrel( angles, direction.Length() );
		}
		else
		{
			// Tanks attempt to mirror the player's angles
			angles = pController->pev->v_angle;
			angles[0] = 0 - angles[0];
		}
	}
	else
	{
		if( IsActive() )
			pev->nextthink = pev->ltime + 0.1f;
		else
			return;

		UpdateSpot();

		pTarget = BestVisibleEnemy();
		if (!pTarget)
		{
			if( IsActive() )
				pev->nextthink = pev->ltime + 2.0f;	// Wait 2 secs
			return;
		}

		// Calculate angle needed to aim at target
		barrelEnd = BarrelPosition();
		targetPosition = pTarget->pev->origin + pTarget->pev->view_ofs;
		float range = ( targetPosition - barrelEnd ).Length();

		if( !InRange( range ) )
			return;

		UTIL_TraceLine( barrelEnd, targetPosition, dont_ignore_monsters, edict(), &tr );

		if( tr.flFraction == 1.0f || tr.pHit == pTarget->edict() )
		{
			if( InRange( range ) && pTarget && pTarget->IsAlive() )
			{
				updateTime = true;
				m_sightOrigin = UpdateTargetPosition( pTarget );
			}
		}

		// Track sight origin
		// !!! I'm not sure what i changed
		direction = m_sightOrigin - pev->origin;
		//direction = m_sightOrigin - barrelEnd;
		angles = UTIL_VecToAngles( direction );

		// Calculate the additional rotation to point the end of the barrel at the target (not the gun's center) 
		AdjustAnglesForBarrel( angles, direction.Length() );
	}

	angles.x = -angles.x;

	// Force the angles to be relative to the center position
	angles.y = m_yawCenter + UTIL_AngleDistance( angles.y, m_yawCenter );
	angles.x = m_pitchCenter + UTIL_AngleDistance( angles.x, m_pitchCenter );

	// Limit against range in y
	if( angles.y > m_yawCenter + m_yawRange )
	{
		angles.y = m_yawCenter + m_yawRange;
		updateTime = false;	// Don't update if you saw the player, but out of range
	}
	else if( angles.y < ( m_yawCenter - m_yawRange ) )
	{
		angles.y = ( m_yawCenter - m_yawRange );
		updateTime = false; // Don't update if you saw the player, but out of range
	}

	if( updateTime )
		m_lastSightTime = gpGlobals->time;

	// Move toward target at rate or less
	float distY = UTIL_AngleDistance( angles.y, pev->angles.y );
	pev->avelocity.y = distY * 10;
	if( pev->avelocity.y > m_yawRate )
		pev->avelocity.y = m_yawRate;
	else if( pev->avelocity.y < -m_yawRate )
		pev->avelocity.y = -m_yawRate;

	// Limit against range in x
	if( angles.x > m_pitchCenter + m_pitchRange )
		angles.x = m_pitchCenter + m_pitchRange;
	else if( angles.x < m_pitchCenter - m_pitchRange )
		angles.x = m_pitchCenter - m_pitchRange;

	// Move toward target at rate or less
	float distX = UTIL_AngleDistance( angles.x, pev->angles.x );
	pev->avelocity.x = distX  * 10;

	if( pev->avelocity.x > m_pitchRate )
		pev->avelocity.x = m_pitchRate;
	else if( pev->avelocity.x < -m_pitchRate )
		pev->avelocity.x = -m_pitchRate;

	// notify the TankSequence if we're (pretty close to) facing the target
	if( m_pSequence && std::fabs( distY ) < 0.1f && std::fabs( distX ) < 0.1f )
		m_pSequence->FacingNotify();

	if (!FStringNull(m_extraBarrelsName))
	{
		CBaseEntity* pTryBarrel = nullptr;
		while((pTryBarrel = UTIL_FindEntityByTargetname(pTryBarrel, STRING(m_extraBarrelsName))) != nullptr)
		{
			CFuncTank* pBarrel = GetFuncTankPointer(pTryBarrel);
			if (pBarrel && pBarrel != this)
			{
				pBarrel->pev->angles = pev->angles;
				pBarrel->TankSpecialThink();

				// update sooner if have any barrels
				pev->nextthink = pev->ltime + 0.05f;
			}
		}
	}

	// firing in tanksequences:
	if ( m_pSequence )
	{
		if ( gpGlobals->time < m_flNextAttack )
			return;

		if ( pev->spawnflags & SF_TANK_SEQFIRE ) // does the sequence want me to fire?
		{
			Vector forward;
			UTIL_MakeVectorsPrivate( pev->angles, forward, NULL, NULL );

			// to make sure the gun doesn't fire too many bullets
			UpdateFireLast();
			TryFire( BarrelPosition(), forward );
			FireBarrels(true, forward);
			UpdateNextAttack();
		}
		return;
	}
	// firing with player-controlled tanks:
	else if( pController )
	{
		if ( gpGlobals->time < m_flNextAttack )
			return;

		if ( pController->pev->button & IN_ATTACK )
		{
			Vector forward;
			UTIL_MakeVectorsPrivate( pev->angles, forward, NULL, NULL );

			// to make sure the gun doesn't fire too many bullets
			UpdateFireLast();

			TryFire( BarrelPosition(), forward, pController );
			FireBarrels(true, forward, pController);

			// HACKHACK -- make some noise (that the AI can hear)
			if ( pController && pController->IsPlayer() && m_iPlayerWeaponVolume >= 0 )
				((CBasePlayer *)pController)->m_iWeaponVolume = m_iPlayerWeaponVolume > 0 ? m_iPlayerWeaponVolume : LOUD_GUN_VOLUME;

			UpdateNextAttack();
		}
	}
	else if( CanFire() && ( ( std::fabs( distX ) < m_pitchTolerance && std::fabs( distY ) < m_yawTolerance ) || ( pev->spawnflags & SF_TANK_LINEOFSIGHT ) ) )
	{
		bool fire = false;
		Vector forward;
		UTIL_MakeVectorsPrivate( pev->angles, forward, NULL, NULL );

		if( pev->spawnflags & SF_TANK_LINEOFSIGHT )
		{
			float length = direction.Length();
			UTIL_TraceLine( barrelEnd, barrelEnd + forward * length, dont_ignore_monsters, edict(), &tr );
			if( tr.pHit == pTarget->edict() )
				fire = true;
		}
		else
			fire = true;

		if( fire )
		{
			TryFire( BarrelPosition(), forward );
			FireBarrels(false, forward);
		}
		else
		{
			m_fireLast = 0;
			ResetBarrelsTimers();
		}
	}
	else
	{
		m_fireLast = 0;
		ResetBarrelsTimers();
	}
}

// If barrel is offset, add in additional rotation
void CFuncTank::AdjustAnglesForBarrel( Vector &angles, float distance )
{
	float r2, d2;

	if( m_barrelPos.y != 0 || m_barrelPos.z != 0 )
	{
		distance -= m_barrelPos.z;
		d2 = distance * distance;
		if( m_barrelPos.y )
		{
			r2 = m_barrelPos.y * m_barrelPos.y;
			if( d2 > r2 )
				angles.y += ( 180.0f / M_PI_F ) * std::atan2( m_barrelPos.y, std::sqrt( d2 - r2 ) );
		}
		if( m_barrelPos.z )
		{
			r2 = m_barrelPos.z * m_barrelPos.z;
			if( d2 > r2 )
				angles.x += ( 180.0f / M_PI_F ) * std::atan2( -m_barrelPos.z, std::sqrt( d2 - r2 ) );
		}
	}
}

void CFuncTank::TryFire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	if (UTIL_IsMasterTriggered(m_iszFireMaster, pAttacker))
	{
		if (!HaveBullets()) {
			OnEmptyGun();
			return;
		}
		Fire( barrelEnd, forward, pAttacker ? pAttacker : this );
	}
}

void CFuncTank::FireBarrels(bool controlledOrScripted, const Vector &forward, CBaseEntity *pAttacker)
{
	if (!FStringNull(m_extraBarrelsName))
	{
		CBaseEntity* pTryBarrel = nullptr;
		while((pTryBarrel = UTIL_FindEntityByTargetname(pTryBarrel, STRING(m_extraBarrelsName))) != nullptr)
		{
			CFuncTank* pBarrel = GetFuncTankPointer(pTryBarrel);
			if (pBarrel && pBarrel != this)
			{
				if (!controlledOrScripted || gpGlobals->time >= pBarrel->m_flNextAttack)
				{
					if (controlledOrScripted)
						pBarrel->UpdateFireLast();
					pBarrel->TryFire(pBarrel->BarrelPosition(), forward, pAttacker);
					if (controlledOrScripted)
						pBarrel->UpdateNextAttack();
				}
			}
		}
	}
}

void CFuncTank::ResetBarrelsTimers()
{
	if (!FStringNull(m_extraBarrelsName))
	{
		CBaseEntity* pTryBarrel = nullptr;
		while((pTryBarrel = UTIL_FindEntityByTargetname(pTryBarrel, STRING(m_extraBarrelsName))) != nullptr)
		{
			CFuncTank* pBarrel = GetFuncTankPointer(pTryBarrel);
			if (pBarrel && pBarrel != this)
			{
				pBarrel->m_fireLast = 0;
			}
		}
	}
}

// Fire targets and spawn sprites
void CFuncTank::Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	if( m_fireLast != 0 )
	{
		if( m_iszSpriteSmoke )
		{
			CSprite *pSprite = CSprite::SpriteCreateAndAnimateOnce( STRING( m_iszSpriteSmoke ), barrelEnd, RANDOM_FLOAT( 15.0f, 20.0f ) );
			pSprite->SetTransparency( m_smokeRenderMode ? m_smokeRenderMode : kRenderTransAlpha, (int)pev->rendercolor.x, (int)pev->rendercolor.y, (int)pev->rendercolor.z, 255, kRenderFxNone );
			pSprite->pev->velocity.z = RANDOM_FLOAT( 40.0f, 80.0f );
			pSprite->SetScale( m_spriteScale );
		}
		if( m_iszSpriteFlash )
		{
			CSprite *pSprite = CSprite::SpriteCreateAndAnimateOnce( STRING( m_iszSpriteFlash ), barrelEnd, 60 );
			pSprite->SetTransparency( kRenderTransAdd, 255, 255, 255, 255, kRenderFxNoDissipation );
			pSprite->SetScale( m_spriteScale );

			// Hack Hack, make it stick around for at least 100 ms.
			pSprite->pev->nextthink += 0.1f;
		}

		//LRC
		if (!FStringNull(m_iszLocusFire))
		{
			CBaseEntity* pFireProxy = BarrelFireProxy();
			FireTargets(STRING(m_iszLocusFire), pFireProxy, this);
		}

		SUB_UseTargets( this );
	}
	m_fireLast = gpGlobals->time;
}

void CFuncTank::TankTrace( const Vector &vecStart, const Vector &vecForward, const Vector &vecSpread, TraceResult &tr )
{
	// get circular gaussian spread
	float x, y, z;
	do
	{
		x = RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f );
		y = RANDOM_FLOAT( -0.5f, 0.5f ) + RANDOM_FLOAT( -0.5f, 0.5f );
		z = x * x + y * y;
	} while( z > 1 );
	Vector vecDir = vecForward +
		x * vecSpread.x * gpGlobals->v_right +
		y * vecSpread.y * gpGlobals->v_up;
	Vector vecEnd;

	vecEnd = vecStart + vecDir * 4096;
	UTIL_TraceLine( vecStart, vecEnd, dont_ignore_monsters, edict(), &tr );
}
	
void CFuncTank::StartRotSound()
{
	if( !pev->noise || ( pev->spawnflags & SF_TANK_SOUNDON ) )
		return;
	pev->spawnflags |= SF_TANK_SOUNDON;
	EMIT_SOUND( edict(), CHAN_STATIC, STRING( pev->noise ), 0.85, ATTN_NORM );
}

void CFuncTank::StopRotSound()
{
	if( pev->spawnflags & SF_TANK_SOUNDON )
		STOP_SOUND( edict(), CHAN_STATIC, STRING( pev->noise ) );
	pev->spawnflags &= ~SF_TANK_SOUNDON;
}

class CFuncTankGun : public CFuncTank
{
public:
	void Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker ) override;
	void KeyValue( KeyValueData *pkvd ) override;

	enum
	{
		GIB_POLICY_DEFAULT,
		GIB_POLICY_NORMAL,
		GIB_POLICY_NEVER,
		GIB_POLICY_ALWAYS,
	};

	int m_gibPolicy;

	int	Save(CSave &save) override;
	int	Restore(CRestore &restore) override;
	static TYPEDESCRIPTION m_SaveData[];
};

LINK_ENTITY_TO_CLASS( func_tank, CFuncTankGun )
LINK_ENTITY_TO_CLASS( func_tank_of, CFuncTankGun )

TYPEDESCRIPTION CFuncTankGun::m_SaveData[] =
{
	DEFINE_FIELD(CFuncTankGun, m_gibPolicy, FIELD_INTEGER),
};

IMPLEMENT_SAVERESTORE( CFuncTankGun, CFuncTank )

void CFuncTankGun::Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	if( m_fireLast != 0 )
	{
		// FireBullets needs gpGlobals->v_up, etc.
		UTIL_MakeAimVectors( pev->angles );

		int bulletCount = (int)( ( gpGlobals->time - m_fireLast ) * m_fireRate );
		if( bulletCount > 0 )
		{
			for( int i = 0; i < bulletCount && HaveBullets(); i++ )
			{
				if (m_bulletType != TANK_BULLET_NONE)
				{
					float flDamage = 0.0f;
					if (m_iBulletDamage)
					{
						flDamage = m_iBulletDamage;
					}
					else
					{
						switch (m_bulletType) {
						case TANK_BULLET_9MM:
							flDamage = GetSkillValue("9mm_bullet");
							break;
						case TANK_BULLET_MP5:
							flDamage = GetSkillValue("9mmAR_bullet");
							break;
						case TANK_BULLET_12MM:
							flDamage = GetSkillValue("12mm_bullet");
							break;
						default:
							break;
						}
					}
					DamageInfo damageInfo{flDamage, DMG_BULLET};

					switch(m_gibPolicy)
					{
					case GIB_POLICY_NORMAL:
						break;
					case GIB_POLICY_NEVER:
						damageInfo.SetGibPolicy(GIB_NEVER);
						break;
					case GIB_POLICY_ALWAYS:
						damageInfo.SetGibPolicy(GIB_ALWAYS);
						break;
					default:
						if (flDamage > 16.0f)
						{
							damageInfo.SetGibPolicy(GIB_ALWAYS);
						}
						else
						{
							damageInfo.SetGibPolicy(GIB_NEVER);
						}
						break;
					}
					FireBullets( 1, barrelEnd, forward, gTankSpread[m_spread], 4096, damageInfo, 1, pAttacker->pev );
					RemoveBullet();
				}
				else
					break;
			}
			CFuncTank::Fire( barrelEnd, forward, pAttacker );
		}
	}
	else
		CFuncTank::Fire( barrelEnd, forward, pAttacker );
}

void CFuncTankGun::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "bullet_gib_policy"))
	{
		m_gibPolicy = atof(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
		CFuncTank::KeyValue(pkvd);
}

class CFuncTankLaser : public CFuncTank
{
public:
	void Activate() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker ) override;
	void TankSpecialThink() override;
	CLaser *GetLaser();

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];
	void StopFire() override;

	void UpdateOnRemove() override;

private:
	EHANDLE m_hLaser;
	float m_laserTime;
	bool m_checkedLaser;
};

LINK_ENTITY_TO_CLASS( func_tanklaser, CFuncTankLaser )
LINK_ENTITY_TO_CLASS( func_tanklaser_of, CFuncTankLaser )

TYPEDESCRIPTION	CFuncTankLaser::m_SaveData[] =
{
	DEFINE_FIELD( CFuncTankLaser, m_hLaser, FIELD_EHANDLE ),
	DEFINE_FIELD( CFuncTankLaser, m_laserTime, FIELD_TIME ),
	DEFINE_FIELD( CFuncTankLaser, m_checkedLaser, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CFuncTankLaser, CFuncTank )

void CFuncTankLaser::Activate()
{
	CFuncTank::Activate();

	bool checkedLaserBefore = m_checkedLaser;
	CLaser* pLaser = GetLaser();
	if (!pLaser)
	{
		if (!checkedLaserBefore)
		{
			UTIL_Remove( this );
			ALERT( at_error, "Laser tank with no env_laser!\n" );
		}
	}
	else
	{
		ClearBits(pev->flags, FL_ALWAYSTHINK);
		pLaser->TurnOff();
	}
}

void CFuncTankLaser::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "laserentity" ) )
	{
		pev->message = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else
		CFuncTank::KeyValue( pkvd );
}

CLaser *CFuncTankLaser::GetLaser()
{
	if (FBitSet(pev->flags, FL_KILLME))
		return NULL;

	if (m_checkedLaser)
	{
		CLaser* pLaser = m_hLaser.Entity<CLaser>();
		if (pLaser)
			return pLaser;
	}

	// don't try finding the laser again if it was deleted
	m_checkedLaser = true;

	edict_t	*pentLaser = FIND_ENTITY_BY_TARGETNAME( NULL, STRING( pev->message ) );
	while( !FNullEnt( pentLaser ) )
	{
		// Found the landmark
		if( FClassnameIs( pentLaser, "env_laser" ) )
		{
			m_hLaser = CBaseEntity::Instance( pentLaser );
			return m_hLaser.Entity<CLaser>();
		}
		else
			pentLaser = FIND_ENTITY_BY_TARGETNAME( pentLaser, STRING( pev->message ) );
	}

	return nullptr;
}

void CFuncTankLaser::TankSpecialThink()
{
	CLaser* pLaser = m_hLaser.Entity<CLaser>();
	if (pLaser && (gpGlobals->time > m_laserTime) && pLaser->IsOn()) {
		ClearBits(pev->flags, FL_ALWAYSTHINK);
		pLaser->TurnOff();
	}
}

void CFuncTankLaser::Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	TraceResult tr;

	CLaser* pLaser = GetLaser();
	if( m_fireLast != 0 && pLaser )
	{
		// TankTrace needs gpGlobals->v_up, etc.
		UTIL_MakeAimVectors( pev->angles );

		int bulletCount = (int)( ( gpGlobals->time - m_fireLast ) * m_fireRate );
		if( bulletCount )
		{
			for( int i = 0; i < bulletCount && HaveBullets(); i++ )
			{
				pLaser->pev->origin = barrelEnd;
				TankTrace( barrelEnd, forward, gTankSpread[m_spread], tr );

				m_laserTime = gpGlobals->time;
				pLaser->TurnOn();
				if (pev->solid != SOLID_NOT)
					SetBits(pev->flags, FL_ALWAYSTHINK);
				pLaser->pev->dmgtime = gpGlobals->time - 1.0f;
				pLaser->FireAtPoint( tr, pAttacker->pev );
				pLaser->pev->nextthink = 0;
				RemoveBullet();
			}
			CFuncTank::Fire( barrelEnd, forward, pAttacker );
		}
	}
	else
	{
		CFuncTank::Fire( barrelEnd, forward, pAttacker );
	}
}

void CFuncTankLaser::StopFire()
{
	CLaser* pLaser = m_hLaser.Entity<CLaser>();
	if (pLaser)
		pLaser->TurnOff();
}

void CFuncTankLaser::UpdateOnRemove()
{
	CFuncTank::UpdateOnRemove();
	m_hLaser = 0;
}

class CFuncTankRocket : public CFuncTank
{
public:
	void Precache() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker ) override;
	const char* ProjectileName();
	EntityOverrides GetProjectileOverrides();

	int	Save( CSave &save ) override;
	int	Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	string_t m_projectileName;
	string_t m_projectileEntTemplate;
	float m_detonationDelay;
	float m_projectileSpeed;
};

LINK_ENTITY_TO_CLASS( func_tankrocket, CFuncTankRocket )
LINK_ENTITY_TO_CLASS( func_tankrocket_of, CFuncTankRocket )

TYPEDESCRIPTION	CFuncTankRocket::m_SaveData[] =
{
	DEFINE_FIELD( CFuncTankRocket, m_projectileName, FIELD_STRING ),
	DEFINE_FIELD( CFuncTankRocket, m_projectileEntTemplate, FIELD_STRING ),
	DEFINE_FIELD( CFuncTankRocket, m_detonationDelay, FIELD_FLOAT ),
	DEFINE_FIELD( CFuncTankRocket, m_projectileSpeed, FIELD_FLOAT ),
};
IMPLEMENT_SAVERESTORE( CFuncTankRocket, CFuncTank )

void CFuncTankRocket::Precache()
{
	int variant = 0;
	const char* projectileClassname = GetRealProjectileClassname(ProjectileName(), variant);

	UTIL_PrecacheOther(projectileClassname, GetProjectileOverrides());
	CFuncTank::Precache();
}

void CFuncTankRocket::KeyValue(KeyValueData *pkvd)
{
	if (FStrEq(pkvd->szKeyName, "projectile_name"))
	{
		m_projectileName = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "projectile_ent_template"))
	{
		m_projectileEntTemplate = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "detonation_delay"))
	{
		m_detonationDelay = atof(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "projectile_speed"))
	{
		m_projectileSpeed = atof(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
		CFuncTank::KeyValue( pkvd );
}

const char* CFuncTankRocket::ProjectileName()
{
	if (FStringNull(m_projectileName))
		return "rpg_rocket";
	return STRING(m_projectileName);
}

EntityOverrides CFuncTankRocket::GetProjectileOverrides()
{
	EntityOverrides entityOverrides;
	entityOverrides.entTemplate = m_projectileEntTemplate;
	entityOverrides.ownerEntTemplate = m_entTemplate;
	return entityOverrides;
}

void CFuncTankRocket::Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	if( m_fireLast != 0 )
	{
		int bulletCount = (int)( ( gpGlobals->time - m_fireLast ) * m_fireRate );
		if( bulletCount > 0 )
		{
			int variant = 0;
			const char* projectileClassname = GetRealProjectileClassname(ProjectileName(), variant);
			EntityOverrides entityOverrides = GetProjectileOverrides();

			for( int i = 0; i < bulletCount && HaveBullets(); i++ )
			{
				ProjectileParameters params(projectileClassname, barrelEnd, pev->angles, forward, pAttacker ? pAttacker : this, entityOverrides);
				params.variant = variant;
				if (m_detonationDelay > 0)
					params.time = m_detonationDelay;
				if (m_projectileSpeed > 0)
					params.speedOverride = m_projectileSpeed;
				CBaseEntity::CreateAndLaunchAsProjectile(params);

				RemoveBullet();
			}
			CFuncTank::Fire( barrelEnd, forward, pAttacker );
		}
	}
	else
		CFuncTank::Fire( barrelEnd, forward, pAttacker );
}

class CFuncTankMortar : public CFuncTank
{
public:
	void KeyValue( KeyValueData *pkvd ) override;
	void Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker ) override;
};

LINK_ENTITY_TO_CLASS( func_tankmortar, CFuncTankMortar )
LINK_ENTITY_TO_CLASS( func_tankmortar_of, CFuncTankMortar )

void CFuncTankMortar::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "iMagnitude" ) )
	{
		pev->impulse = atoi( pkvd->szValue );
		pkvd->fHandled = true;
	}
	else
		CFuncTank::KeyValue( pkvd );
}

void CFuncTankMortar::Fire( const Vector &barrelEnd, const Vector &forward, CBaseEntity *pAttacker )
{
	if( m_fireLast != 0 )
	{
		int bulletCount = (int)( ( gpGlobals->time - m_fireLast ) * m_fireRate );
		// Only create 1 explosion
		if( bulletCount > 0 )
		{
			TraceResult tr;

			// TankTrace needs gpGlobals->v_up, etc.
			UTIL_MakeAimVectors( pev->angles );

			TankTrace( barrelEnd, forward, gTankSpread[m_spread], tr );

			ExplosionCreate( tr.vecEndPos, pev->angles, edict(), pev->impulse, true, pev );

			RemoveBullet();
			CFuncTank::Fire( barrelEnd, forward, pAttacker );
		}
	}
	else
		CFuncTank::Fire( barrelEnd, forward, pAttacker );
}

//============================================================================
// FUNC TANK CONTROLS
//============================================================================

LINK_ENTITY_TO_CLASS( func_tankcontrols, CFuncTankControls )
LINK_ENTITY_TO_CLASS( func_tankcontrols_of, CFuncTankControls )

TYPEDESCRIPTION	CFuncTankControls::m_SaveData[] =
{
	DEFINE_FIELD(CFuncTankControls, m_active, FIELD_BOOLEAN),
	DEFINE_FIELD(CFuncTankControls, m_pController, FIELD_CLASSPTR),
	DEFINE_FIELD(CFuncTankControls, m_vecControllerUsePos, FIELD_VECTOR)
};

IMPLEMENT_SAVERESTORE( CFuncTankControls, CBaseEntity )

int CFuncTankControls::ObjectCaps() 
{ 
	return ( CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_IMPULSE_USE; 
}

bool CFuncTankControls::OnControls(entvars_t* pevTest)
{
	if ((m_vecControllerUsePos - pevTest->origin).IsLengthLessThan(30))
		return true;

	return false;
}

void CFuncTankControls::CheckAnyTanksLeft(CFuncTank* pBesidesMe)
{
	CBaseEntity* tryTank = nullptr;
	while( ( tryTank = UTIL_FindEntityByTargetname( tryTank, STRING( pev->target ) ) ) )
	{
		if (tryTank != pBesidesMe && GetFuncTankPointer(tryTank))
			return;
	}
	ReleaseController();
}

void CFuncTankControls::ReleaseTanks()
{
	CBaseEntity* tryTank = nullptr;
	while( ( tryTank = UTIL_FindEntityByTargetname( tryTank, STRING( pev->target ) ) ) )
	{
		CFuncTank* pTank = GetFuncTankPointer(tryTank);
		if (pTank)
		{
			pTank->StopControl(this);
		}
	}
}

void CFuncTankControls::ReleaseController()
{
	if (m_pController)
	{
		// bring back player's weapons
		if ( m_pController->m_pActiveItem )
			m_pController->m_pActiveItem->Deploy();

		m_pController->m_iHideHUD &= ~(HIDEHUD_WEAPONS);
		m_pController->m_hTankControls = 0;

		m_pController = nullptr;
	}
	m_active = false;
}

void CFuncTankControls::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// LRC- rewritten to allow TankControls to be the thing that handles the relationship
	// between the player and one or more faithful tanks.
	CBaseEntity* tryTank = nullptr;

	if ( !m_pController && useType != USE_OFF )
	{
		// if not activated by a player, don't work.
		if (!pActivator || !pActivator->IsPlayer())
			return;
		CBasePlayer* pPlayer = (CBasePlayer*)pActivator;
		// if I've already got a controller, or the player's already using
		// another controls, then forget it.
		if (m_active || pPlayer->m_hTankControls != 0)
			return;

		//LRC- Now uses FindEntityByTargetname, so that aliases work.
		//TODO: we don't support aliases in Featureful yet
		while( ( tryTank = UTIL_FindEntityByTargetname( tryTank, STRING( pev->target ) ) ) )
		{
			CFuncTank* pTank = GetFuncTankPointer(tryTank);
			if (pTank)
			{
				if (pTank->StartControl(pPlayer, this))
				{
					m_active = true;
				}
			}
		}
		if (m_active)
		{
			// we found at least one tank to use, so holster player's weapon
			m_pController = pPlayer;
			m_pController->m_hTankControls = this;
			if ( m_pController->m_pActiveItem )
			{
				m_pController->m_pActiveItem->Holster();
				m_pController->pev->weaponmodel = 0;
				m_pController->pev->viewmodel = 0;
			}

			m_pController->m_iHideHUD |= HIDEHUD_WEAPONS;

			// remember where the player's standing, so we can tell when he walks away
			m_vecControllerUsePos = m_pController->pev->origin;
		}
	}
	else if (m_pController && useType != USE_ON)
	{
		// player stepped away or died, most likely.
		ReleaseTanks();
		ReleaseController();
	}
}

void CFuncTankControls::UpdateOnRemove()
{
	if (m_active)
	{
		ReleaseTanks();
		ReleaseController();
	}
}

void CFuncTankControls::Spawn()
{
	pev->solid = SOLID_TRIGGER;
	pev->movetype = MOVETYPE_NONE;
	pev->effects |= EF_NODRAW;
	SET_MODEL( ENT( pev ), STRING( pev->model ) );

	UTIL_SetSize( pev, pev->mins, pev->maxs );
	UTIL_SetOrigin( pev, pev->origin );

	//pev->nextthink = gpGlobals->time + 0.3f;	// After all the func_tank's have spawned

	CBaseEntity::Spawn();
}

//============================================================================
//LRC - Scripted Tank Sequence
//============================================================================

LINK_ENTITY_TO_CLASS( scripted_tanksequence, CTankSequence )

TYPEDESCRIPTION	CTankSequence::m_SaveData[] =
{
	DEFINE_FIELD( CTankSequence, m_iszEntity, FIELD_STRING ),
	DEFINE_FIELD( CTankSequence, m_iszEnemy, FIELD_STRING ),
	DEFINE_FIELD( CTankSequence, m_iUntil, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_fDuration, FIELD_FLOAT ),
	DEFINE_FIELD( CTankSequence, m_iTurn, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_iShoot, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_iActive, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_iControllable, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_iLaserSpot, FIELD_INTEGER ),
	DEFINE_FIELD( CTankSequence, m_hTank, FIELD_EHANDLE ),
};

IMPLEMENT_SAVERESTORE( CTankSequence, CBaseEntity )

int	CTankSequence::ObjectCaps()
{
	return (CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION);
}

void CTankSequence::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iUntil"))
	{
		m_iUntil = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iTurn"))
	{
		m_iTurn = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iShoot"))
	{
		m_iShoot = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iActive"))
	{
		m_iActive = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iControllable"))
	{
		m_iControllable = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iLaserSpot"))
	{
		m_iLaserSpot = atoi(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszEntity"))
	{
		m_iszEntity = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszEnemy"))
	{
		m_iszEnemy = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = true;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

void CTankSequence::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	bool hasTank = GetTank() != nullptr;
	if (!ShouldToggle(useType, hasTank)) return;

	if (!hasTank)
	{
		// take control of the tank, start the sequence

		CFuncTank* pTank = GetFuncTankPointer(UTIL_FindEntityByTargetname(nullptr, STRING(m_iszEntity)));
		if (!pTank)
		{
			ALERT(at_error, "Invalid or missing tank \"%s\" for scripted_tanksequence!\n", STRING(m_iszEntity));
			return;
		}

		// check whether it's being controlled by another sequence
		if (pTank->m_pSequence)
			return;

		// check whether it's being controlled by the player
		if (pTank->m_pControls)
		{
			if (pev->spawnflags & SF_TSEQ_DUMPPLAYER)
			{
				pTank->StopControl( pTank->m_pControls );
			}
			else if (!FBitSet(pev->spawnflags, SF_TSEQ_DUMPPLAYER))
			{
				//ALERT(at_debug, "scripted_tanksequence can't take tank away from player\n");
				return;
			}
		}

		//passed all the tests, so we can now take control of it.
		if (m_iTurn == TSEQ_TURN_ENEMY)
		{
			CBaseEntity *pEnemy;
			if (m_iszEnemy)
				pEnemy = UTIL_FindEntityGeneric(STRING(m_iszEnemy), pTank->pev->origin, pTank->m_maxRange );
			else
				pEnemy = pTank->BestVisibleEnemy();

			if (pEnemy)
			{
				pTank->m_hSequenceEnemy = pEnemy;
				pTank->StartSequence(this);
			}
		}
		else
		{
			pTank->StartSequence(this);
		}

		if (m_iShoot == TSEQ_SHOOT_ALWAYS)
			pTank->pev->spawnflags |= SF_TANK_SEQFIRE;
		else
			pTank->pev->spawnflags &= ~SF_TANK_SEQFIRE;

		m_hTank = pTank;
		if (m_fDuration)
		{
			SetThink(&CTankSequence::TimeOutThink );
			pev->nextthink = gpGlobals->time + m_fDuration;
		}
	}
	else // don't check UNTIL_TRIGGER - any UNTIL value can be prematurely ended.
	{
		//disable any other end conditions
		pev->nextthink = 0;

		// release control of the tank
		StopSequence();
	}
}

void CTankSequence::FacingNotify()
{
	if (m_iUntil == TSEQ_UNTIL_FACING)
	{
		SetThink(&CTankSequence::EndThink);
		pev->nextthink = gpGlobals->time;
	}
	else if (m_iShoot == TSEQ_SHOOT_FACING)
	{
		GetTank()->pev->spawnflags |= SF_TANK_SEQFIRE;
	}
}

void CTankSequence::DeadEnemyNotify()
{
	if (m_iUntil == TSEQ_UNTIL_DEATH)
	{
		SetThink(&CTankSequence::EndThink);
		pev->nextthink = gpGlobals->time;
	}
	//	else
	//		m_pTank->pev->spawnflags &= ~SF_TANK_SEQFIRE; // if the enemy's dead, stop firing
}

void CTankSequence::EndThink()
{
	//the sequence has expired. Release control of the tank.
	StopSequence();
	if (!FStringNull(pev->target))
		FireTargets(STRING(pev->target), this, this);
}

void CTankSequence::TimeOutThink()
{
	//the sequence has timed out. Release control of the tank.
	StopSequence();
	if (!FStringNull(pev->netname))
		FireTargets(STRING(pev->netname), this, this);
}

void CTankSequence::StopSequence()
{
	CFuncTank* pTank = GetTank();
	if (!pTank)
	{
		ALERT(at_error, "TankSeq: StopSequence with no tank!\n");
		return; // this shouldn't happen. Just insurance...
	}

	// if we're doing "shoot at end", fire that shot now.
	if (m_iShoot == TSEQ_SHOOT_ONCE)
	{
		pTank->m_fireLast = gpGlobals->time - 1.0f / pTank->m_fireRate; // exactly one shot.
		Vector forward;
		UTIL_MakeVectorsPrivate( pTank->pev->angles, forward, NULL, NULL );
		pTank->TryFire( pTank->BarrelPosition(), forward );
	}

	if (m_iLaserSpot)
	{
		if (pTank->pev->spawnflags & SF_TANK_LASERSPOT && m_iLaserSpot != TSEQ_FLAG_ON)
		{
			pTank->pev->spawnflags &= ~SF_TANK_LASERSPOT;
		}
		else if (!FBitSet(pTank->pev->spawnflags, SF_TANK_LASERSPOT) && m_iLaserSpot != TSEQ_FLAG_OFF)
		{
			pTank->pev->spawnflags |= SF_TANK_LASERSPOT;
		}
	}

	if (m_iControllable)
	{
		if (pTank->pev->spawnflags & SF_TANK_CANCONTROL && m_iControllable != TSEQ_FLAG_ON)
		{
			pTank->pev->spawnflags &= ~SF_TANK_CANCONTROL;
		}
		else if (!(pTank->pev->spawnflags & SF_TANK_CANCONTROL) && m_iControllable != TSEQ_FLAG_OFF)
		{
			pTank->pev->spawnflags |= SF_TANK_CANCONTROL;
		}
	}

	pTank->StopSequence();

	if (!FBitSet(pev->spawnflags, SF_TSEQ_REPEATABLE))
		UTIL_Remove( this );

	if (pTank->IsActive() && (m_iActive == TSEQ_FLAG_OFF || m_iActive == TSEQ_FLAG_TOGGLE))
	{
		pTank->TankDeactivate();
		if (pTank->m_pSpot) pTank->m_pSpot->pev->effects |= EF_NODRAW;
	}
	else if (!pTank->IsActive() && (m_iActive == TSEQ_FLAG_ON || m_iActive == TSEQ_FLAG_TOGGLE))
	{
		pTank->TankActivate();
		if (pTank->m_pSpot) pTank->m_pSpot->Revive();
	}

	m_hTank = 0;
}
