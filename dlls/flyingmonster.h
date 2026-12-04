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
// Base class for flying monsters.  This overrides the movement test & execution code from CBaseMonster
#pragma once
#if !defined(FLYINGMONSTER_H)
#define FLYINGMONSTER_H

#include "basemonster.h"

class CFlyingMonster : public CBaseMonster
{
public:
	int 		CheckLocalMove( const Vector &vecStart, const Vector &vecEnd, CBaseEntity *pTarget, float *pflDist, int flags = 0 ) override;// check validity of a straight move through space
	Activity	GetStoppedActivity() override;
	KilledResult	Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib ) override;
	void		Stop() override;
	float		ChangeYaw( int yawSpeed ) override;
	void		HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	void		MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval ) override;
	void		Move( float flInterval = 0.1 ) override;
	bool ShouldAdvanceRoute( float flWaypointDist ) override;

	inline void	SetFlyingMomentum( float momentum ) { m_momentum = momentum; }
	inline void	SetFlyingFlapSound( const char *pFlapSound ) { m_pFlapSound = pFlapSound; }
	inline void	SetFlyingSpeed( float speed ) { m_flightSpeed = speed; }
	float		CeilingZ( const Vector &position );
	float		FloorZ( const Vector &position );
	bool		ProbeZ( const Vector &position, const Vector &probe, float *pFraction );
	Vector	DoProbe(const Vector &Probe, const Vector& myVelocity);
	void	FlyAwayFromGround();
	Vector	GetSteeringVector(const Vector& start, float probeLength, const Vector& myVelocity);
	Vector	SetFlyVelocityWithSteer(const Vector& myVelocity, const Vector& SteeringVector);
	void	SmoothAngles(const Vector& myVelocity);

	// UNDONE:  Save/restore this stuff!!!
protected:
	Vector		m_vecTravel;		// Current direction
	float		m_flightSpeed;		// Current flight speed (decays when not flapping or gliding)
	float		m_stopTime;			// Last time we stopped (to avoid switching states too soon)
	float		m_momentum;			// Weight for desired vs. momentum velocity
	const char	*m_pFlapSound;
	float		m_flLastZYawTime;	// Last frame time Z was changed when yaw was changed
};
#endif //FLYINGMONSTER_H
