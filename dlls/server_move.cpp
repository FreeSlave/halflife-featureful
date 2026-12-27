#include "server_move.h"
#include "enginecallback.h"
#include "util.h"

#define MOVE_STEP_HEIGHT		18	// how high a walking monster steps up. Same as default sv_stepsize
#define MOVE_MIN_DROP			36	// a step down probes at least this far. Same as default sv_stepsize * 2
#define MOVE_DROP_HEIGHTS		3	// ...or this many times the monster's height
#define MOVE_TALL_MONSTER		96	// taller monsters start the probe higher
#define MOVE_TALL_MARGIN		16
#define MOVE_HEAD_MARGIN		8	// a walker whose head would be under water stops
#define CHASE_DIR_DEADZONE		10.0f	// goal offsets below this need no turn on that axis. Same as in engine
#define CHASE_DIR_NONE			-1.0f	// same as in engine

bool IsHurtingContents( int contents )
{
	return contents == CONTENTS_LAVA || contents == CONTENTS_SLIME;
}

bool SV_MoveStep( edict_t *ent, Vector vecMove, bool relink )
{
	TraceResult tr;
	Vector vecOldOrigin = ent->v.origin;
	Vector vecNewOrigin = ent->v.origin + vecMove;

	if ( FBitSet(ent->v.flags, ( FL_FLY|FL_SWIM )) )
	{
		TRACE_MONSTER_HULL( ent, ent->v.origin, vecNewOrigin, dont_ignore_monsters, ent, &tr );

		const Vector vecFeet = tr.vecEndPos + Vector( 0, 0, ent->v.mins.z + 1 );

		// the contents are masked with ~2 here, which no engine contents value passes
		if ( FBitSet(ent->v.flags, FL_SWIM) && ent->v.waterlevel <= WL_Feet && UTIL_PointContents( vecFeet ) != CONTENTS_WATER )
			return false;

		if ( FBitSet(ent->v.flags, FL_FLY ) && ent->v.waterlevel == WL_NotInWater && UTIL_PointContents( vecFeet ) == CONTENTS_WATER )
			return false;

		if ( tr.flFraction != 1.0f )
			return false;

		ent->v.origin = tr.vecEndPos;

		if ( relink )
			UTIL_SetOrigin( &ent->v, ent->v.origin );

		return true;
	}

	const float stepHeight = MOVE_STEP_HEIGHT; //TODO: take from sv_stepsize?
	const float moveDropHeight = MOVE_MIN_DROP; //TODO: sv_stepsize * 2?

	vecNewOrigin.z += stepHeight;

	Vector vecEnd = vecNewOrigin;
	const float height = ent->v.size.z;

	// the deeper check when dropping off the ledge
	vecEnd.z -= Q_max( MOVE_DROP_HEIGHTS * height, moveDropHeight );

	TRACE_MONSTER_HULL( ent, vecNewOrigin, vecEnd, dont_ignore_monsters, ent, &tr );

	if ( tr.fAllSolid )
		return false;

	if ( tr.fStartSolid )
	{
		vecNewOrigin.z -= stepHeight;
		TRACE_MONSTER_HULL( ent, vecNewOrigin, vecEnd, dont_ignore_monsters, ent, &tr );

		if ( tr.fAllSolid || tr.fStartSolid )
			return false;
	}

	if ( ent->v.size.z > MOVE_TALL_MONSTER )
	{
		float flRaise = ent->v.size.z - MOVE_TALL_MONSTER - MOVE_TALL_MARGIN;

		vecEnd.z += flRaise;
		vecNewOrigin.z += flRaise;
		TRACE_MONSTER_HULL( ent, vecNewOrigin, vecEnd, dont_ignore_monsters, ent, &tr );

		if ( tr.fAllSolid )
			return false;

		if ( tr.fStartSolid )
		{
			vecNewOrigin.z -= stepHeight;
			TRACE_MONSTER_HULL( ent, vecNewOrigin, vecEnd, dont_ignore_monsters, ent, &tr );

			if ( tr.fAllSolid || tr.fStartSolid )
				return false;
		}
	}

	// a walker outside liquid won't step into lava or slime, or deep water
	int oldContents = UTIL_PointContents( vecOldOrigin );

	if ( !IsHurtingContents( oldContents ) && oldContents != CONTENTS_WATER )
	{
		int newContents = UTIL_PointContents( tr.vecEndPos );

		if ( IsHurtingContents( newContents ) )
			return false;

		if ( newContents == CONTENTS_WATER
			&& UTIL_PointContents( tr.vecEndPos + Vector( 0, 0, ent->v.size.z - MOVE_HEAD_MARGIN ) ) == CONTENTS_WATER )
		{
			return false;
		}
	}

	if ( tr.flFraction == 1.0f )
	{
		if ( FBitSet( ent->v.flags, FL_PARTIALGROUND ) )
		{
			ent->v.origin += vecMove;
			if ( relink )
				UTIL_SetOrigin( &ent->v, ent->v.origin );
			ClearBits(ent->v.flags, FL_ONGROUND);

			return true;
		}
		return false;
	}

	ent->v.origin = tr.vecEndPos;

	// don't call SV_CheckBottom

	// dropped more than a step: keep the step height and fall the rest
	if ( vecOldOrigin.z - ent->v.origin.z > MOVE_STEP_HEIGHT )
	{
		ent->v.origin = vecOldOrigin + vecMove - Vector( 0, 0, MOVE_STEP_HEIGHT );

		if ( !relink )
			return true;

		UTIL_SetOrigin( &ent->v, ent->v.origin );
		ClearBits(ent->v.flags, ( FL_ONGROUND | FL_PARTIALGROUND ));
	}
	else
	{
		ClearBits(ent->v.flags, FL_PARTIALGROUND);
	}

	ent->v.groundentity = tr.pHit;

	if ( relink )
		UTIL_SetOrigin( &ent->v, ent->v.origin );

	return true;
}

// Same as in engine
bool SV_StepDirection( edict_t *ent, float yaw, float dist )
{
	yaw = yaw * ( M_PI_F * 2.0f ) / 360;

	Vector vecMove( std::cos( yaw ) * dist, std::sin( yaw ) * dist, 0 );

	return SV_MoveStep( ent, vecMove, true );
}

// Same as the engine SV_NewChaseDir, except for setting the flags in the end
// Try the direct diagonal, then each axis, the old heading, then every direction
bool SV_NewChaseDir( edict_t *actor, Vector vecGoal, float dist )
{
	float olddir = UTIL_AngleMod( 45 * (int)( actor->v.ideal_yaw / 45 ) );
	float turnaround = UTIL_AngleMod( olddir - 180 );

	float deltax = vecGoal.x - actor->v.origin.x;
	float deltay = vecGoal.y - actor->v.origin.y;
	float d[3];
	float tdir;

	if ( deltax > CHASE_DIR_DEADZONE )
		d[1] = 0.0f;
	else if ( deltax < -CHASE_DIR_DEADZONE )
		d[1] = 180.0f;
	else
		d[1] = CHASE_DIR_NONE;

	if ( deltay < -CHASE_DIR_DEADZONE )
		d[2] = 270.0f;
	else if ( deltay > CHASE_DIR_DEADZONE )
		d[2] = 90.0f;
	else
		d[2] = CHASE_DIR_NONE;

	// try direct route (215 is the engine's typo for 225)
	if ( d[1] != CHASE_DIR_NONE && d[2] != CHASE_DIR_NONE )
	{
		if ( d[1] == 0.0f )
			tdir = d[2] == 90.0f ? 45.0f : 315.0f;
		else
			tdir = d[2] == 90.0f ? 135.0f : 215.0f;

		if ( tdir != turnaround && SV_StepDirection( actor, tdir, dist ) )
			return true;
	}

	// try other directions
	if ( RANDOM_LONG(0, 1) != 0 || fabs( deltay ) > fabs( deltax ) )
	{
		tdir = d[1];
		d[1] = d[2];
		d[2] = tdir;
	}

	if ( d[1] != CHASE_DIR_NONE && d[1] != turnaround && SV_StepDirection( actor, d[1], dist ) )
		return true;

	if ( d[2] != CHASE_DIR_NONE && d[2] != turnaround && SV_StepDirection( actor, d[2], dist ) )
		return true;

	// there is no direct path to the goal, so pick another direction
	if ( olddir != CHASE_DIR_NONE && SV_StepDirection( actor, olddir, dist ) )
		return true;

	if ( RANDOM_LONG(0, 1) != 0 )
	{
		for ( tdir = 0; tdir <= 315.0f; tdir += 45.0f )
		{
			if ( tdir != turnaround && SV_StepDirection( actor, tdir, dist ) )
				return true;
		}
	}
	else
	{
		for ( tdir = 315.0f; tdir >= 0; tdir -= 45.0f )
		{
			if ( tdir != turnaround && SV_StepDirection( actor, tdir, dist ) )
				return true;
		}
	}

	if ( turnaround != CHASE_DIR_NONE && SV_StepDirection( actor, turnaround, dist ) )
		return true;

	// well, we're stuck somehow.
	actor->v.ideal_yaw = olddir;

	if ( !ENT_IS_ON_FLOOR( actor ) )
		ClearBits(actor->v.flags, FL_ONGROUND);

	return false;
}
