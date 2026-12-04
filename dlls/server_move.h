#pragma once
#ifndef SERVER_MOVE_H
#define SERVER_MOVE_H

#include "extdll.h"

bool SV_MoveStep( edict_t *ent, Vector vecMove, bool relink );
bool SV_NewChaseDir( edict_t *actor, Vector vecGoal, float dist );
bool SV_StepDirection( edict_t *ent, float yaw, float dist );

#endif
