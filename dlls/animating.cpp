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
/*

===== monsters.cpp ========================================================

  Monster-related utility code

*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "animation.h"
#include "saverestore.h"
#include "scriptevent.h"

TYPEDESCRIPTION	CBaseAnimating::m_SaveData[] =
{
	DEFINE_FIELD( CBaseAnimating, m_flFrameRate, FIELD_FLOAT ),
	DEFINE_FIELD( CBaseAnimating, m_flGroundSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CBaseAnimating, m_flLastEventCheck, FIELD_TIME ),
	DEFINE_FIELD( CBaseAnimating, m_fSequenceFinished, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBaseAnimating, m_fSequenceLoops, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBaseAnimating, m_minAnimEventFrame, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CBaseAnimating, CBaseDelay )

//=========================================================
// StudioFrameAdvance - advance the animation frame up to the current time
// if an flInterval is passed in, only advance animation that number of seconds
//=========================================================
float CBaseAnimating::StudioFrameAdvance( float flInterval )
{
	if( flInterval == 0.0f )
	{
		flInterval = gpGlobals->time - pev->animtime;
		if( flInterval <= 0.001f )
		{
			pev->animtime = gpGlobals->time;
			return 0.0f;
		}
	}
	if( !pev->animtime )
		flInterval = 0.0f;

	pev->frame += flInterval * m_flFrameRate * pev->framerate;
	pev->animtime = gpGlobals->time;

	if( pev->frame < 0.0f || pev->frame >= 256.0f )
	{
		if( m_fSequenceLoops )
			pev->frame -= (int)( pev->frame / 256.0f ) * 256.0f;
		else
			pev->frame = ( pev->frame < 0.0f ) ? 0.0f : 255.0f;
		m_fSequenceFinished = true;	// just in case it wasn't caught in GetEvents
	}

	return flInterval;
}

//=========================================================
// LookupActivity
//=========================================================
int CBaseAnimating::LookupActivity( int activity )
{
	ASSERT( activity != 0 );
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if (activity == ACT_REGEN)
	{
		const EntTemplate* entTemplate = GetMyEntTemplate();
		if (entTemplate)
		{
			const EntTemplate::ActiveRegeneration& regen = entTemplate->GetActiveRegenerationRules();
			if (!regen.sequence.empty())
			{
				int sequence = LookupSequence(regen.sequence.c_str());
				if (sequence != -1)
					return sequence;
			}
		}
		return LookupRegenerationActivity();
	}
	else if (activity == ACT_JUMP)
	{
		const EntTemplate* entTemplate = GetMyEntTemplate();
		if (entTemplate)
		{
			const EntTemplate::Jumping& jumping = entTemplate->GetJumping();
			if (jumping.startSequence.has_value())
			{
				if (jumping.startSequence->empty())
				{
					return CBaseAnimating::LookupJumpActivity();
				}
				else
				{
					return LookupSequence(jumping.startSequence->c_str());
				}
			}
		}
		return LookupJumpActivity();
	}

	int result = ::LookupActivity( pmodel, pev, activity );
	if (result == ACTIVITY_NOT_AVAILABLE)
	{
		switch (activity) {
		case ACT_BARNACLE_HIT:
		case ACT_BARNACLE_PULL:
		case ACT_BARNACLE_CHOMP:
		case ACT_BARNACLE_CHEW:
			return ::LookupActivity(pmodel, pev, ACT_IDLE);
		default:
			break;
		}
	}
	return result;
}

//=========================================================
// LookupActivityHeaviest
//
// Get activity with highest 'weight'
//
//=========================================================
int CBaseAnimating::LookupActivityHeaviest( int activity )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	return ::LookupActivityHeaviest( pmodel, pev, activity );
}

//=========================================================
//=========================================================
int CBaseAnimating::LookupSequence( const char *label )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	return ::LookupSequence( pmodel, label );
}

const char *CBaseAnimating::GetSequenceName( int iSequence )
{
	if (iSequence == -1)
	{
		return nullptr;
	}

	void* pmodel = GET_MODEL_PTR(edict());

	if (!pmodel)
		return nullptr;

	return ::GetSequenceName( pmodel, iSequence );
}

//=========================================================
//=========================================================
void CBaseAnimating::ResetSequenceInfo()
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	GetSequenceInfo( pmodel, pev, &m_flFrameRate, &m_flGroundSpeed );
	m_fSequenceLoops = ( ( GetSequenceFlags() & STUDIO_LOOPING ) != 0 );
	pev->animtime = gpGlobals->time;
	pev->framerate = 1.0;
	m_fSequenceFinished = false;
	m_flLastEventCheck = gpGlobals->time;
	m_minAnimEventFrame = 0;
}

//=========================================================
//=========================================================
int CBaseAnimating::GetSequenceFlags()
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	return ::GetSequenceFlags( pmodel, pev );
}

//=========================================================
// DispatchAnimEvents
//=========================================================
extern cvar_t animeventfix;
extern cvar_t anim_dispatch_fix;

void CBaseAnimating::DispatchAnimEvents( float flInterval )
{
	MonsterEvent_t	event;

	void *pmodel = GET_MODEL_PTR( ENT( pev ) );
	if (!pmodel)
		return;

	float flStart, flEnd;
	if (anim_dispatch_fix.value)
	{
		// TODO: untested. Is it better?
		flStart = m_flLastEventCheck;
		flEnd = pev->frame;

		if ( !m_fSequenceLoops && m_fSequenceFinished )
		{
			// This magic number here is necessary to fix
			// events on last frame getting skipped.
			// To do so we go slightly further in the animation range so monster catches it before current think is over
			// Valve sets flEnd to 1.01 here
			// so we do the same but in Goldsrc's frame cycle range
			flEnd = 258.5f;
		}
		m_flLastEventCheck = flEnd;
	}
	else
	{
		// FIXME: I have to do this or some events get missed, and this is probably causing the problem below
		flInterval = 0.1f;

		// FIX: this still sometimes hits events twice
		flStart = pev->frame + ( m_flLastEventCheck - pev->animtime ) * m_flFrameRate * pev->framerate;
		flEnd = pev->frame + flInterval * m_flFrameRate * pev->framerate;
		m_flLastEventCheck = pev->animtime + flInterval;

		m_fSequenceFinished = false;
		if( flEnd >= 256.0f || flEnd <= 0.0f )
			m_fSequenceFinished = true;
	}

	int index = 0;

	int latestAnimEventFrame = 0;
	bool handledEvent = false;
	while( ( index = GetAnimationEvent( pmodel, pev, &event, flStart, flEnd, index, latestAnimEventFrame, m_minAnimEventFrame, m_fSequenceLoops ) ) != 0 )
	{
		handledEvent = true;
		HandleAnimEvent( &event );
	}
	if (m_fSequenceLoops)
		m_minAnimEventFrame = 0;
	else if (handledEvent && animeventfix.value)
		m_minAnimEventFrame = latestAnimEventFrame + 1;
}

//=========================================================
//=========================================================
float CBaseAnimating::SetBoneController( int iController, float flValue )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	return SetController( pmodel, pev, iController, flValue );
}

//=========================================================
//=========================================================
void CBaseAnimating::InitBoneControllers()
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	SetController( pmodel, pev, 0, 0.0 );
	SetController( pmodel, pev, 1, 0.0 );
	SetController( pmodel, pev, 2, 0.0 );
	SetController( pmodel, pev, 3, 0.0 );
}

//=========================================================
//=========================================================
float CBaseAnimating::SetBlending( int iBlender, float flValue )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	return ::SetBlending( pmodel, pev, iBlender, flValue );
}

//=========================================================
//=========================================================
void CBaseAnimating::GetBonePosition( int iBone, Vector &origin, Vector &angles )
{
	GET_BONE_POSITION( ENT( pev ), iBone, origin, angles );
}

//=========================================================
//=========================================================
void CBaseAnimating::GetAttachment( int iAttachment, Vector &origin, Vector &angles )
{
	GET_ATTACHMENT( ENT( pev ), iAttachment, origin, angles );
}

//=========================================================
//=========================================================
int CBaseAnimating::FindTransition( int iEndingSequence, int iGoalSequence, int *piDir )
{
	void *pmodel = GET_MODEL_PTR( ENT( pev ) );

	if( piDir == NULL )
	{
		int iDir;
		int sequence = ::FindTransition( pmodel, iEndingSequence, iGoalSequence, &iDir );
		if( iDir != 1 )
			return -1;
		else
			return sequence;
	}

	return ::FindTransition( pmodel, iEndingSequence, iGoalSequence, piDir );
}

void CBaseAnimating::SetBodygroup( int iGroup, int iValue )
{
	::SetBodygroup( GET_MODEL_PTR( ENT( pev ) ), pev, iGroup, iValue );
}

int CBaseAnimating::GetBodygroup( int iGroup )
{
	return ::GetBodygroup( GET_MODEL_PTR( ENT( pev ) ), pev, iGroup );
}

int CBaseAnimating::ExtractBbox( int sequence, float *mins, float *maxs )
{
	return ::ExtractBbox( GET_MODEL_PTR( ENT( pev ) ), sequence, mins, maxs );
}

//=========================================================
//=========================================================

void CBaseAnimating::SetSequenceBox()
{
	Vector mins, maxs;

	// Get sequence bbox
	if( ExtractBbox( pev->sequence, mins, maxs ) )
	{
		// expand box for rotation
		// find min / max for rotations
		float yaw = pev->angles.y * ( M_PI_F / 180.0f );

		Vector xvector, yvector;
		xvector.x = std::cos( yaw );
		xvector.y = std::sin( yaw );
		yvector.x = -std::sin( yaw );
		yvector.y = std::cos( yaw );
		Vector bounds[2];

		bounds[0] = mins;
		bounds[1] = maxs;

		Vector rmin( 9999.0f, 9999.0f, 9999.0f );
		Vector rmax( -9999.0f, -9999.0f, -9999.0f );
		Vector base, transformed;

		for( int i = 0; i <= 1; i++ )
		{
			base.x = bounds[i].x;
			for( int j = 0; j <= 1; j++ )
			{
				base.y = bounds[j].y;
				for( int k = 0; k <= 1; k++ )
				{
					base.z = bounds[k].z;

					// transform the point
					transformed.x = xvector.x * base.x + yvector.x * base.y;
					transformed.y = xvector.y * base.x + yvector.y * base.y;
					transformed.z = base.z;

					if( transformed.x < rmin.x )
						rmin.x = transformed.x;
					if( transformed.x > rmax.x )
						rmax.x = transformed.x;
					if( transformed.y < rmin.y )
						rmin.y = transformed.y;
					if( transformed.y > rmax.y )
						rmax.y = transformed.y;
					if( transformed.z < rmin.z )
						rmin.z = transformed.z;
					if( transformed.z > rmax.z )
						rmax.z = transformed.z;
				}
			}
		}
		rmin.z = 0.0f;
		rmax.z = rmin.z + 1.0f;
		UTIL_SetSize( pev, rmin, rmax );
	}
}

bool CBaseAnimating::SetSequenceSafeBox(float minHalfSide, float forcedHalfSide)
{
	Vector mins, maxs;

	// Get sequence bbox
	if (ExtractBbox(pev->sequence, mins, maxs))
	{
		if (forcedHalfSide > 0.0f)
		{
			mins.x = mins.y = -forcedHalfSide;
			maxs.x = maxs.y = forcedHalfSide;
		}

		// expand box for rotation
		// find min / max for rotations
		float yaw = pev->angles.y * (M_PI_F / 180.0f);

		Vector xvector, yvector;
		xvector.x = std::cos(yaw);
		xvector.y = std::sin(yaw);
		yvector.x = -std::sin(yaw);
		yvector.y = std::cos(yaw);
		Vector bounds[2];

		bounds[0] = mins;
		bounds[1] = maxs;

		Vector rmin(9999, 9999, 9999);
		Vector rmax(-9999, -9999, -9999);
		Vector base, transformed;

		for (int i = 0; i <= 1; i++)
		{
			base.x = bounds[i].x;
			for (int j = 0; j <= 1; j++)
			{
				base.y = bounds[j].y;
				for (int k = 0; k <= 1; k++)
				{
					base.z = bounds[k].z;

					// transform the point
					transformed.x = xvector.x*base.x + yvector.x*base.y;
					transformed.y = xvector.y*base.x + yvector.y*base.y;
					transformed.z = base.z;

					if (transformed.x < rmin.x)
						rmin.x = transformed.x;
					if (transformed.x > rmax.x)
						rmax.x = transformed.x;
					if (transformed.y < rmin.y)
						rmin.y = transformed.y;
					if (transformed.y > rmax.y)
						rmax.y = transformed.y;
					if (transformed.z < rmin.z)
						rmin.z = transformed.z;
					if (transformed.z > rmax.z)
						rmax.z = transformed.z;
				}
			}
		}

		if (minHalfSide > 0.0f)
		{
			if (rmin.x > -minHalfSide)
				rmin.x = -minHalfSide;
			if (rmin.y > -minHalfSide)
				rmin.y = -minHalfSide;

			if (rmax.x < minHalfSide)
				rmax.x = minHalfSide;
			if (rmax.y < minHalfSide)
				rmax.y = minHalfSide;
		}

		rmin.x = std::round(rmin.x);
		rmin.y = std::round(rmin.y);
		rmin.z = std::round(rmin.z);
		rmax.x = std::round(rmax.x);
		rmax.y = std::round(rmax.y);
		rmax.z = std::round(rmax.z);

		//ALERT(at_console, "Setting %s size to (%g, %g, %g) - (%g, %g, %g)\n", STRING(pev->classname), rmin.x, rmin.y, rmin.z, rmax.x, rmax.y, rmax.z);
		UTIL_SetSize(pev, rmin, rmax);
		return true;
	}
	return false;
}

bool CBaseAnimating::HandleBaseAnimEvent(MonsterEvent_t *pEvent)
{
	switch(pEvent->event)
	{
	case SCRIPT_EVENT_SOUND:			// Play a named wave file
		EmitSound( CHAN_BODY, pEvent->options, VOL_NORM, ATTN_IDLE );
		return true;
	case SCRIPT_EVENT_SOUND_VOICE:
		EmitSound( CHAN_VOICE, pEvent->options, VOL_NORM, ATTN_IDLE );
		return true;
	case SCRIPT_EVENT_SOUND_VOICE_BODY:
		EmitSound( CHAN_BODY, pEvent->options, VOL_NORM, ATTN_NORM );
		return true;
	case SCRIPT_EVENT_SOUND_VOICE_VOICE:
		EmitSound( CHAN_VOICE, pEvent->options, VOL_NORM, ATTN_NORM );
		return true;
	case SCRIPT_EVENT_SOUND_VOICE_WEAPON:
		EmitSound( CHAN_WEAPON, pEvent->options, VOL_NORM, ATTN_NORM );
		return true;
	case SCRIPT_EVENT_SOUNDSCRIPT:
		EmitSoundScript(pEvent->options);
		return true;
	case SCRIPT_EVENT_SENTENCE_RND1:		// Play a named sentence group 33% of the time
		if (RANDOM_LONG( 0, 2 ) == 0)
			return true;
		// fall through...
	case SCRIPT_EVENT_SENTENCE:			// Play a named sentence group
		SENTENCEG_PlayRndSz( edict(), pEvent->options, 1.0, ATTN_IDLE, 0, 100 );
		return true;
	default:
		return false;
	}
}
