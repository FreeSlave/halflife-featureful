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
// Robin, 4-22-98: Moved set_suicide_frame() here from player.cpp to allow us to
//				   have one without a hardcoded player.mdl in tf_client.cpp

/*

===== client.cpp ========================================================

  client/server game specific stuff

*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "saverestore.h"
#include "player.h"
#include "spectator.h"
#include "client.h"
#include "soundent.h"
#include "gamerules.h"
#include "game.h"
#include "customentity.h"
#include "weapons.h"
#include "weaponinfo.h"
#include "usercmd.h"
#include "netadr.h"
#include "pm_shared.h"
#include "nodes.h"
#include "game.h"
#include "common_soundscripts.h"
#include "tex_materials.h"
#include "unicode.h"
#include "mod_features.h"
#include "error_collector.h"

extern DLL_GLOBAL bool		g_fGameOver;
extern DLL_GLOBAL unsigned int		g_ulFrameCount;

extern void CopyToBodyQue( entvars_t* pev );
extern int giPrecacheGrunt;
extern int gmsgSayText;

extern cvar_t allow_spectators;

extern int g_teamplay;

void LinkUserMessages();

/*
 * used by kill command and disconnect command
 * ROBIN: Moved here from player.cpp, to allow multiple player models
 */
void set_suicide_frame( entvars_t *pev )
{
	if( !FStrEq( STRING( pev->model ), "models/player.mdl" ) )
		return; // allready gibbed

	//pev->frame = $deatha11;
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_TOSS;
	pev->deadflag = DEAD_DEAD;
	pev->nextthink = -1.0f;
}


/*
===========
ClientConnect

called when a player connects to a server
============
*/
qboolean ClientConnect( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] )
{
	return g_pGameRules->ClientConnected( pEntity, pszName, pszAddress, szRejectReason );

// a client connecting during an intermission can cause problems
//	if( intermission_running )
//		ExitIntermission();
}

/*
===========
ClientDisconnect

called when a player disconnects from a server

GLOBALS ASSUMED SET:  g_fGameOver
============
*/
void ClientDisconnect( edict_t *pEntity )
{
	CBasePlayer* pPlayer = (CBasePlayer*)CBaseEntity::Instance(pEntity);
	if (pPlayer)
		pPlayer->m_bConnected = false;

	if( g_fGameOver )
		return;

	char text[256] = "";
	if( pEntity->v.netname )
		safe_snprintf( text, sizeof( text ), "- %s has left the game\n", STRING( pEntity->v.netname ));

	MESSAGE_BEGIN( MSG_ALL, gmsgSayText, NULL );
		WRITE_BYTE( ENTINDEX( pEntity ) );
		WRITE_STRING( text );
	MESSAGE_END();

	CSound *pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( pEntity ) );

	// since this client isn't around to think anymore, reset their sound.
	if( pSound )
	{
		pSound->Reset();
	}

	// since the edict doesn't get deleted, fix it so it doesn't interfere.
	pEntity->v.takedamage = DAMAGE_NO;// don't attract autoaim
	pEntity->v.solid = SOLID_NOT;// nonsolid
	pEntity->v.effects = 0;// clear any effects
	pEntity->v.flags = 0;// clear any flags
	UTIL_SetOrigin( &pEntity->v, pEntity->v.origin );

	const int clientIndex = ENTINDEX(pEntity) - 1;
	g_PlayerFullyInitialized[clientIndex] = false;

	g_pGameRules->ClientDisconnected( pEntity );
}

// called by ClientKill and DeadThink
void respawn( entvars_t *pev, bool fCopyCorpse )
{
	if( gpGlobals->coop || gpGlobals->deathmatch )
	{
		if( fCopyCorpse )
		{
			// make a copy of the dead body for appearances sake
			CopyToBodyQue( pev );
		}

		// respawn player
		GetClassPtr( (CBasePlayer *)pev )->Spawn();
	}
	else
	{       // restart the entire server
		SERVER_COMMAND( "reload\n" );
	}
}

/*
============
ClientKill

Player entered the suicide command

GLOBALS ASSUMED SET:  g_ulModelIndexPlayer
============
*/
void ClientKill( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;

	CBasePlayer *pl = (CBasePlayer*)CBasePlayer::Instance( pev );

	if( pl->m_fNextSuicideTime > gpGlobals->time )
		return;  // prevent suiciding too ofter

	pl->m_fNextSuicideTime = gpGlobals->time + 1.0f;  // don't let them suicide for 5 seconds after suiciding

	// have the player kill themself
	pev->health = 0;
	pl->m_inSuicide = true;
	pl->Killed( pev, pev, GIB_NEVER );
	pl->m_inSuicide = false;

	//pev->modelindex = g_ulModelIndexPlayer;
	//pev->frags -= 2;		// extra penalty
	//respawn( pev );
}

/*
===========
ClientPutInServer

called each time a player is spawned
============
*/
void ClientPutInServer( edict_t *pEntity )
{
	CBasePlayer *pPlayer;

	entvars_t *pev = &pEntity->v;

	pPlayer = GetClassPtr( (CBasePlayer *)pev );
	pPlayer->SetCustomDecalFrames( -1 ); // Assume none;
	pPlayer->m_bConnected = true;
	pPlayer->SetPrefsFromUserinfo( g_engfuncs.pfnGetInfoKeyBuffer( pEntity ) );

	// Allocate a CBasePlayer for pev, and call spawn
	pPlayer->Spawn();

	// Reset interpolation during first frame
	pPlayer->pev->effects |= EF_NOINTERP;

	pPlayer->pev->iuser1 = 0;
	pPlayer->pev->iuser2 = 0;
}

#include "voice_gamemgr.h"
extern CVoiceGameMgr g_VoiceGameMgr;

//// HOST_SAY
// String comes in as
// say blah blah blah
// or as
// blah blah blah
//
void Host_Say( edict_t *pEntity, int teamonly )
{
	CBasePlayer *client;
	int		j;
	char	*p; //, *pc;
	char	text[128];
	char    szTemp[256];
	const char *cpSay = "say";
	const char *cpSayTeam = "say_team";
	const char *pcmd = CMD_ARGV( 0 );

	// We can get a raw string now, without the "say " prepended
	if( CMD_ARGC() == 0 )
		return;

	entvars_t *pev = &pEntity->v;
	CBasePlayer* player = GetClassPtr( (CBasePlayer *)pev );

	//Not yet.
	if( player->m_flNextChatTime > gpGlobals->time )
		 return;

	if( !stricmp( pcmd, cpSay ) || !stricmp( pcmd, cpSayTeam ) )
	{
		if( CMD_ARGC() >= 2 )
		{
			p = (char *)CMD_ARGS();
		}
		else
		{
			// say with a blank message, nothing to do
			return;
		}
	}
	else  // Raw text, need to prepend argv[0]
	{
		if( CMD_ARGC() >= 2 )
		{
			safe_snprintf( szTemp, sizeof( szTemp ), "%s %s", (char *)pcmd, (char *)CMD_ARGS() );
		}
		else
		{
			// Just a one word command, use the first word...sigh
			strncpyEnsureTermination( szTemp, (char *)pcmd );
		}

		p = szTemp;
	}

	// remove quotes if present
	if( p && *p == '"' )
	{
		p++;
		p[strlen( p ) - 1] = 0;
	}

	if( !p || !p[0] || !Q_UnicodeValidate ( p ) )
		return;  // no character found, so say nothing

	// turn on color set 2  (color on,  no sound)
	if( player->IsObserver() && ( teamonly ) )
		safe_snprintf( text, sizeof( text ), "%c(SPEC) %s: ", 2, STRING( pEntity->v.netname ) );
	else if( teamonly )
		safe_snprintf( text, sizeof( text ), "%c(TEAM) %s: ", 2, STRING( pEntity->v.netname ) );
	else
		safe_snprintf( text, sizeof( text ), "%c%s: ", 2, STRING( pEntity->v.netname ) );

	j = sizeof( text ) - 2 - strlen( text );  // -2 for /n and null terminator
	if( (int)strlen( p ) > j )
		p[j] = 0;

	strcat( text, p );
	strcat( text, "\n" );

	player->m_flNextChatTime = gpGlobals->time + CHAT_INTERVAL;

	// loop through all players
	// Start with the first player.
	// This may return the world in single player if the client types something between levels or during spawn
	// so check it, or it will infinite loop

	client = NULL;
	while( ( ( client = (CBasePlayer*)UTIL_FindEntityByClassname( client, "player" ) ) != NULL ) && ( !FNullEnt( client->edict() ) ) )
	{
		if( !client->pev )
			continue;

		if( client->edict() == pEntity )
			continue;

		if( !( client->IsNetClient() ) )	// Not a client ? (should never be true)
			continue;
		// can the receiver hear the sender? or has he muted him?
		if( g_VoiceGameMgr.PlayerHasBlockedPlayer( client, player ) )
			continue;
		if( !player->IsObserver() && teamonly && g_pGameRules->PlayerRelationship( client, CBaseEntity::Instance( pEntity ) ) != GR_TEAMMATE )
			continue;

		// Spectators can only talk to other specs
		if( player->IsObserver() && teamonly )
			if ( !client->IsObserver() )
				continue;

		MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, client->pev );
			WRITE_BYTE( ENTINDEX( pEntity ) );
			WRITE_STRING( text );
		MESSAGE_END();
	}

	// print to the sending client
	MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, &pEntity->v );
		WRITE_BYTE( ENTINDEX( pEntity ) );
		WRITE_STRING( text );
	MESSAGE_END();

	// echo to server console
	g_engfuncs.pfnServerPrint( text );

	const char *temp;
	if( teamonly )
		temp = "say_team";
	else
		temp = "say";

	// team match?
	if( g_teamplay )
	{
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" %s \"%s\"\n",
			STRING( pEntity->v.netname ),
			GETPLAYERUSERID( pEntity ),
			GETPLAYERAUTHID( pEntity ),
			g_engfuncs.pfnInfoKeyValue( g_engfuncs.pfnGetInfoKeyBuffer( pEntity ), "model" ),
			temp,
			p );
	}
	else
	{
		UTIL_LogPrintf( "\"%s<%i><%s><%i>\" %s \"%s\"\n",
			STRING( pEntity->v.netname ),
			GETPLAYERUSERID( pEntity ),
			GETPLAYERAUTHID( pEntity ),
			GETPLAYERUSERID( pEntity ),
			temp,
			p );
	}
}

/*
===========
ClientCommand
called each time a player uses a "cmd" command
============
*/
static bool CanRunCheatCommand(entvars_t *pev)
{
	if (CheatsEnabled())
		return true;
	ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s is available only when cheats enabled\n", CMD_ARGV(0)));
	return false;
}

static bool CanRunDeveloperCommand(entvars_t *pev)
{
	if (IsDeveloperModeOn())
		return true;
	ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s is available only in developer mode\n", CMD_ARGV(0)));
	return false;
}

static void PrintEntityKeyValues(entvars_t* pev, CBaseEntity* pEntity)
{
	const int end = CMD_ARGC();

	ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs(
					"Found '%s' at (%3.1f, %3.1f, %3.1f). Reading key-values\n", STRING(pEntity->pev->classname),
					pEntity->pev->origin.x, pEntity->pev->origin.y, pEntity->pev->origin.z));

	for (int i=2; i<end; ++i)
	{
		const char* keyName = CMD_ARGV(i);
		const CKeyValue keyValue = ReadEntvarKeyvalue(pEntity->pev, keyName);

		if (!keyValue.keyType)
		{
			ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s: unknown keyvalue!\n", keyName));
		}
		else
		{
			switch (keyValue.keyType) {
			case KEY_TYPE_STRING:
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s = %s\n", keyName, STRING(keyValue.sVal)));
				break;
			case KEY_TYPE_FLOAT:
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s = %g\n", keyName, keyValue.fVal));
				break;
			case KEY_TYPE_INT:
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s = %d\n", keyName, keyValue.iVal));
				break;
			case KEY_TYPE_VECTOR:
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s = (%g, %g, %g)\n", keyName, keyValue.vVal.x, keyValue.vVal.y, keyValue.vVal.z));
				break;
			case KEY_TYPE_EDICT:
			{
				if (keyValue.eVal)
				{
					ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s is entity of classname '%s' and targetname '%s'\n", keyName, STRING(keyValue.eVal->v.classname), STRING(keyValue.eVal->v.targetname)));
				}
				else
				{
					ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s is null\n", keyName));
				}
			}
				break;
			default:
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("%s: can't print value of field type %d\n", keyName, keyValue.fieldType));
				break;
			}
		}
	}
}

// Use CMD_ARGV,  CMD_ARGV, and CMD_ARGC to get pointers the character string command.
void ClientCommand( edict_t *pEntity )
{
	const char *pcmd = CMD_ARGV( 0 );
	const char *pstr;

	// Is the client spawned yet?
	if( !pEntity->pvPrivateData )
		return;

	entvars_t *pev = &pEntity->v;
	CBasePlayer* pPlayer = GetClassPtr( (CBasePlayer *)pev );

	auto removeEntity = [pEntity](CBaseEntity* pRemoveEnt)
	{
		if (pRemoveEnt && pRemoveEnt->entindex() > gpGlobals->maxClients)
		{
			ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs("Removing %s \"%s\"\n", STRING(pRemoveEnt->pev->classname), STRING(pRemoveEnt->pev->targetname)));
			UTIL_Remove(pRemoveEnt);
		}
	};

	if( FStrEq( pcmd, "say" ) )
	{
		Host_Say( pEntity, 0 );
	}
	else if( FStrEq( pcmd, "say_team" ) )
	{
		Host_Say( pEntity, 1 );
	}
	else if( FStrEq( pcmd, "fullupdate" ) )
	{
		pPlayer->ForceClientDllUpdate();
	}
	else if( FStrEq(pcmd, "give" ) )
	{
		if( CanRunCheatCommand(pev) )
		{
			string_t iszItem = ALLOC_STRING( CMD_ARGV( 1 ) );	// Make a copy of the classname
			pPlayer->GiveNamedItem( STRING( iszItem ) );
		}
	}
	else if( FStrEq(pcmd, "give_inventory" ) )
	{
		if( CanRunCheatCommand(pev) )
		{
			const char* inventoryItemName = CMD_ARGV( 1 );
			if (*inventoryItemName)
			{
				string_t iszItem = ALLOC_STRING(inventoryItemName);
				int count = 1;
				if (CMD_ARGC() > 2)
				{
					count = atoi(CMD_ARGV(2));
				}
				if (count > 0)
				{
					pPlayer->GiveInventoryItem(iszItem, count > 0 ? count : 1);
				}
				else
				{
					ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "Invalid number of inventory items to give!\n" );
				}
			}
			else
			{
				ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "Need an inventory item name!\n" );
			}
		}
	}
	else if( FStrEq(pcmd, "remove_inventory" ) )
	{
		if( CanRunCheatCommand(pev) )
		{
			const char* inventoryItemName = CMD_ARGV( 1 );
			if (*inventoryItemName)
			{
				string_t iszItem = ALLOC_STRING(inventoryItemName);
				int count = 1;
				if (CMD_ARGC() > 2)
				{
					count = atoi(CMD_ARGV(2));
				}
				if (count > 0)
				{
					pPlayer->RemoveInventoryItem(iszItem, count > 0 ? count : 1);
				}
				else
				{
					ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "Invalid number of inventory items to remove!\n" );
				}
			}
			else
			{
				ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "Need an inventory item name!\n" );
			}
		}
	}
	else if( FStrEq( pcmd, "fire" ) )
	{
		if( CanRunCheatCommand(pev) )
		{
			const bool entityUnderCrosshair = CMD_ARGC() <= 1 || FStrEq( CMD_ARGV(1), "!cross" );
			USE_TYPE useType = USE_TOGGLE;
			float value = 0.0f;
			if (CMD_ARGC() >= 3)
			{
				const char* useTypeName = CMD_ARGV(2);
				if (stricmp(useTypeName, "on") == 0)
					useType = USE_ON;
				else if (stricmp(useTypeName, "off") == 0)
					useType = USE_OFF;
				else if (stricmp(useTypeName, "set") == 0)
				{
					useType = USE_SET;
					if (CMD_ARGC() >= 4)
					{
						value = atof(CMD_ARGV(3));
					}
				}
			}

			if (entityUnderCrosshair)
			{
				CBaseEntity *pHitEnt = FindEntityForward(pPlayer);
				if( pHitEnt )
				{
					pHitEnt->Use( pPlayer, pPlayer, useType, value );
					ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs( "Fired %s \"%s\"\n", STRING( pHitEnt->pev->classname ), STRING( pHitEnt->pev->targetname ) ) );
				}
			}
			else
			{
				FireTargets( CMD_ARGV( 1 ), pPlayer, pPlayer, useType, value );
			}
		}
	}
	else if( FStrEq( pcmd, "ent_remove" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			const bool entityUnderCrosshair = CMD_ARGC() <= 1 || FStrEq(CMD_ARGV(1), "") || FStrEq( CMD_ARGV(1), "!cross" );

			if (entityUnderCrosshair)
			{
				CBaseEntity *pHitEnt = FindEntityForward(pPlayer);
				if (pHitEnt && pHitEnt->entindex() > gpGlobals->maxClients)
				{
					UTIL_Remove(pHitEnt);
				}
			}
			else
			{
				const char* removeTarget = CMD_ARGV(1);

				int index  = atoi(removeTarget);

				if (index > 0)
				{
					if (index < gpGlobals->maxEntities)
						removeEntity(CBaseEntity::OwnInstance(INDEXENT(index)));
					else
						ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("Can't remove entity by index %d: the index is out of bounds\n", index));
				}
				else
				{
					CBaseEntity* pRemoveEnt = UTIL_FindEntityByTargetname(nullptr, removeTarget);
					if (pRemoveEnt)
					{
						removeEntity(pRemoveEnt);
					}
					pRemoveEnt = UTIL_FindEntityByClassname(nullptr, removeTarget);
					if (pRemoveEnt)
					{
						removeEntity(pRemoveEnt);
					}
				}
			}
		}
	}
	else if( FStrEq( pcmd, "ent_remove_all" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			if (CMD_ARGC() < 2)
			{
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs("usage: %s <targetname>/<classname>\n", CMD_ARGV(0)));
			}
			else
			{
				const char* removeTarget = CMD_ARGV(1);

				CBaseEntity* pRemoveEnt = nullptr;
				while((pRemoveEnt = UTIL_FindEntityByTargetname(pRemoveEnt, removeTarget)) != nullptr)
				{
					removeEntity(pRemoveEnt);
				}
				while((pRemoveEnt = UTIL_FindEntityByClassname(pRemoveEnt, removeTarget)) != nullptr)
				{
					removeEntity(pRemoveEnt);
				}
			}
		}
	}
	else if( FStrEq( pcmd, "read_keyvalue" ) )
	{
		if (CanRunDeveloperCommand(pev))
		{
			if (CMD_ARGC() < 3)
			{
				ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("Usage: read_keyvalue <targetname> <keyname>\n"));
			}
			else
			{
				const char* targetName = CMD_ARGV(1);
				const bool entityUnderCrosshair = FStrEq(targetName, "!cross");

				if (entityUnderCrosshair)
				{
					CBaseEntity *pHitEnt = FindEntityForward(pPlayer);
					if (pHitEnt)
					{
						PrintEntityKeyValues(pev, pHitEnt);
					}
					else
					{
						ClientPrint(pev, HUD_PRINTCONSOLE, "Couldn't find any entity under crosshair\n");
					}
				}
				else
				{
					bool foundAny = false;
					CBaseEntity* pEntity = nullptr;
					while((pEntity = UTIL_FindEntityByTargetname(pEntity, targetName)) != nullptr)
					{
						PrintEntityKeyValues(pev, pEntity);
						foundAny = true;
					}
					if (!foundAny)
					{
						ClientPrint(pev, HUD_PRINTCONSOLE, UTIL_VarArgs("Couldn't find any entity by targetname '%s'\n", targetName));
					}
				}
			}
		}
	}
	else if( FStrEq( pcmd, "drop" ) )
	{
		// player is dropping an item.
		pPlayer->DropPlayerItem( CMD_ARGV( 1 ) );
	}
	else if (FStrEq( pcmd, "dropammo") )
	{
		pPlayer->DropAmmo(false);
	}
	else if (FStrEq( pcmd, "dropammo2") )
	{
		pPlayer->DropAmmo(true);
	}
	else if( FStrEq( pcmd, "fov" ) )
	{
		if( CheatsEnabled() && CMD_ARGC() > 1 )
		{
			pPlayer->m_iFOV = atoi( CMD_ARGV( 1 ) );
		}
		else
		{
			CLIENT_PRINTF( pEntity, print_console, UTIL_VarArgs( "\"fov\" is \"%d\"\n", (int)GetClassPtr( (CBasePlayer *)pev )->m_iFOV ) );
		}
	}
	else if( FStrEq( pcmd, "use" ) )
	{
		pPlayer->SelectItem( CMD_ARGV( 1 ) );
	}
	else if( ( ( pstr = strstr( pcmd, "weapon_" ) ) != NULL ) && ( pstr == pcmd ) )
	{
		pPlayer->SelectItem( pcmd );
	}
	else if( FStrEq( pcmd, "lastinv" ) )
	{
		pPlayer->SelectLastItem();
	}
	else if( FStrEq( pcmd, "nightvision" ) )
	{
		pPlayer->NVGToggle();
	}
	else if( FStrEq( pcmd, "spectate" ) ) // clients wants to become a spectator
	{
		if( !pPlayer->IsObserver() )
		{
			// always allow proxies to become a spectator
			if( ( pev->flags & FL_PROXY ) || allow_spectators.value )
			{
				edict_t *pentSpawnSpot = g_pGameRules->GetPlayerSpawnSpot( pPlayer );
				pPlayer->StartObserver( pev->origin, pentSpawnSpot ? VARS( pentSpawnSpot )->angles : Vector() );

				// notify other clients of player switching to spectator mode
				UTIL_ClientPrintAll( HUD_PRINTNOTIFY, UTIL_VarArgs( "%s switched to spectator mode\n",
						( pev->netname && ( STRING( pev->netname ) )[0] != 0 ) ? STRING( pev->netname ) : "unconnected" ) );
			}
			else
				ClientPrint( pev, HUD_PRINTCONSOLE, "Spectator mode is disabled.\n" );
		}
		else
		{
			pPlayer->StopObserver();

			// notify other clients of player left spectators
			UTIL_ClientPrintAll( HUD_PRINTNOTIFY, UTIL_VarArgs( "%s has left spectator mode\n",
					( pev->netname && ( STRING( pev->netname ) )[0] != 0 ) ? STRING( pev->netname ) : "unconnected" ) );
		}
	}
	else if( FStrEq( pcmd, "specmode" ) ) // new spectator mode
	{
		if( pPlayer->IsObserver() )
			pPlayer->Observer_SetMode( atoi( CMD_ARGV( 1 ) ) );
	}
	else if( FStrEq( pcmd, "closemenus" ) )
	{
		// just ignore it
	}
	else if( FStrEq( pcmd, "follownext" ) )	// follow next player
	{
		if( pPlayer->IsObserver() )
			pPlayer->Observer_FindNextPlayer( atoi( CMD_ARGV( 1 ) ) ? true : false );
	}
	else if ( FStrEq( pcmd, "teleport_to" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			Vector pos;
			if (CMD_ARGC() == 4)
			{
				pos.x = atof(CMD_ARGV(1));
				pos.y = atof(CMD_ARGV(2));
				pos.z = atof(CMD_ARGV(3));
			}
			else if (CMD_ARGC() == 2)
			{
				const char* targetname = CMD_ARGV(1);
				CBaseEntity* pFound = UTIL_FindEntityByTargetname(nullptr, targetname);
				if (pFound)
				{
					if (pFound->IsBrushModel())
						pos = pFound->Center();
					else
						pos = pFound->pev->origin;
				}
				else
				{
					ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs("\"teleport_to\": couldn't find entity \"%s\" to teleport to\n", targetname));
					return;
				}
			}
			else
			{
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "\"teleport_to\" expects 3 coordinates or entity name\n");
				return;
			}
			UTIL_SetOrigin(pev, pos);
		}
	}
	else if ( FStrEq( pcmd, "recruit_followers" ) )
	{
		pPlayer->RecruitFollowers();
	}
	else if ( FStrEq( pcmd, "disband_followers" ) )
	{
		pPlayer->DisbandFollowers();
	}
	else if ( FStrEq( pcmd, "close_messagebox" ) )
	{
		if (CMD_ARGC() > 1)
		{
			pPlayer->CloseMessageBox(atoi(CMD_ARGV(1)));
		}
	}
	else if ( FStrEq(pcmd, "make_start_following") || FStrEq(pcmd, "request_start_following") || FStrEq(pcmd, "make_stop_following") || FStrEq(pcmd, "request_stop_following") )
	{
		const bool startFollowing = FStrEq(pcmd, "make_start_following") || FStrEq(pcmd, "request_start_following");

		if (CanRunCheatCommand(pev))
		{
			if (CMD_ARGC() < 2)
			{
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "Need a classname or targetname as an argument!\n");
			}
			else
			{
				const char* name = CMD_ARGV(1);
				if (*name)
				{
					auto doFollowing = [pPlayer, startFollowing](CBaseMonster* pMonster) {
						if (startFollowing)
							pPlayer->MakeStartFollowing(pMonster->MyFollowingMonsterPointer());
						else
							pPlayer->MakeStopFollowing(pMonster->MyFollowingMonsterPointer());
					};

					CBaseEntity *pEntity = nullptr;
					while((pEntity = UTIL_FindEntityByTargetname(pEntity, name)) != nullptr)
					{
						CBaseMonster* pMonster = pEntity->MyMonsterPointer();
						if (pMonster)
							doFollowing(pMonster);
					}
					while((pEntity = UTIL_FindEntityByClassname(pEntity, name)) != nullptr)
					{
						CBaseMonster* pMonster = pEntity->MyMonsterPointer();
						if (pMonster)
							doFollowing(pMonster);
					}
				}
			}
		}
	}
	else if ( FStrEq(pcmd, "buddha" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			if (pPlayer->m_buddha) {
				pPlayer->m_buddha = false;
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "Buddha Mode off\n");
			} else {
				pPlayer->m_buddha = true;
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "Buddha Mode on\n");
			}
		}
	}
	else if ( FStrEq(pcmd, "noclip_fast" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			if (pev->movetype != MOVETYPE_NOCLIP)
			{
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "noclip ON\n");
				pev->movetype = MOVETYPE_NOCLIP;
				g_engfuncs.pfnSetPhysicsKeyValue( pEntity, "ncf", "1" );
			}
			else
			{
				ClientPrint(&pEntity->v, HUD_PRINTCONSOLE, "noclip OFF\n");
				pev->movetype = MOVETYPE_WALK;
				pev->velocity = g_vecZero;
				g_engfuncs.pfnSetPhysicsKeyValue( pEntity, "ncf", "0" );
			}
		}
	}
	else if ( FStrEq(pcmd, "toggle_frozen" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			if (FBitSet(pev->flags, FL_FROZEN))
			{
				ClearBits(pev->flags, FL_FROZEN);
				ClientPrint(pev, HUD_PRINTCONSOLE, "UNFROZEN\n");
			}
			else
			{
				SetBits(pev->flags, FL_FROZEN);
				ClientPrint(pev, HUD_PRINTCONSOLE, "FROZEN\n");
			}
		}
	}
	else if ( FStrEq(pcmd, "reset_screenfade" ) )
	{
		if (CanRunCheatCommand(pev))
		{
			UTIL_ScreenFade(pPlayer, Vector{}, 0, 0, 0, 0, true);
		}
	}
	else if( g_pGameRules->ClientCommand( GetClassPtr( (CBasePlayer *)pev ), pcmd ) )
	{
		// MenuSelect returns true only if the command is properly handled,  so don't print a warning
	}
	else if( FStrEq( pcmd, "VModEnable" ) )
	{
		// clear 'Unknown command: VModEnable' in singleplayer
		return;
	}
	else
	{
		// tell the user they entered an unknown command
		char command[128];

		// check the length of the command (prevents crash)
		// max total length is 192 ...and we're adding a string below ("Unknown command: %s\n")
		strncpyEnsureTermination( command, pcmd );

		// First parse the name and remove any %'s
		for( char *pApersand = command; *pApersand; pApersand++ )
		{
			// Replace it with a space
			if( *pApersand == '%' )
				*pApersand = ' ';
		}

		// tell the user they entered an unknown command
		ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs( "Unknown command: %s\n", command ) );
	}
}

/*
========================
ClientUserInfoChanged

called after the player changes
userinfo - gives dll a chance to modify it before
it gets sent into the rest of the engine.
========================
*/
void ClientUserInfoChanged( edict_t *pEntity, char *infobuffer )
{
	// Is the client spawned yet?
	if( !pEntity->pvPrivateData )
		return;

	// msg everyone if someone changes their name,  and it isn't the first time (changing no name to current name)
	if( pEntity->v.netname && ( STRING( pEntity->v.netname ) )[0] != 0 && !FStrEq( STRING( pEntity->v.netname ), g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) ) )
	{
		char sName[256];
		char *pName = g_engfuncs.pfnInfoKeyValue( infobuffer, "name" );
		strncpyEnsureTermination( sName, pName );

		// First parse the name and remove any %'s
		for( char *pApersand = sName; pApersand != NULL && *pApersand != 0; pApersand++ )
		{
			// Replace it with a space
			if( *pApersand == '%' )
				*pApersand = ' ';
		}

		// Set the name
		g_engfuncs.pfnSetClientKeyValue( ENTINDEX( pEntity ), infobuffer, "name", sName );

		if( gpGlobals->maxClients > 1 )
		{
			char text[256];
			safe_snprintf( text, sizeof( text ), "* %s changed name to %s\n", STRING( pEntity->v.netname ), g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
			MESSAGE_BEGIN( MSG_ALL, gmsgSayText, NULL );
				WRITE_BYTE( ENTINDEX( pEntity ) );
				WRITE_STRING( text );
			MESSAGE_END();
		}

		// team match?
		if( g_teamplay )
		{
			UTIL_LogPrintf( "\"%s<%i><%s><%s>\" changed name to \"%s\"\n",
				STRING( pEntity->v.netname ),
				GETPLAYERUSERID( pEntity ),
				GETPLAYERAUTHID( pEntity ),
				g_engfuncs.pfnInfoKeyValue( infobuffer, "model" ),
				g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
		}
		else
		{
			UTIL_LogPrintf( "\"%s<%i><%s><%i>\" changed name to \"%s\"\n",
				STRING( pEntity->v.netname ),
				GETPLAYERUSERID( pEntity ),
				GETPLAYERAUTHID( pEntity ),
				GETPLAYERUSERID( pEntity ),
				g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
		}
	}

	g_pGameRules->ClientUserInfoChanged( GetClassPtr( (CBasePlayer *)&pEntity->v ), infobuffer );
}

bool g_PlayerFullyInitialized[MAX_CLIENTS];
static int g_serveractive = 0;

std::set<edict_t*> g_parentedEnts;

void RegisterParentedEnt(edict_t* ent)
{
	g_parentedEnts.insert(ent);
}

void UnregisterParentedEnt(edict_t* ent)
{
	g_parentedEnts.erase(ent);
}

void ServerDeactivate()
{
	//ALERT( at_console, "ServerDeactivate()\n" );

	// It's possible that the engine will call this function more times than is necessary
	//  Therefore, only run it one time for each call to ServerActivate
	if( g_serveractive != 1 )
	{
		return;
	}

	g_serveractive = 0;

	// Peform any shutdown operations here...
	//
	memset(g_PlayerFullyInitialized, 0, sizeof(g_PlayerFullyInitialized));
	g_parentedEnts.clear();
}

void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )
{
	//ALERT( at_console, "ServerActivate()\n" );

	// Every call to ServerActivate should be matched by a call to ServerDeactivate
	g_serveractive = 1;

	// Activate can change the entity's position (e.g. func_train), which is important for parenting system, so do a separate loop before Activate loop
	for( int i = clientMax + 1; i < edictCount; i++ )
	{
		if (pEdictList[i].free)
			continue;

		CBaseEntity	*pClass = CBaseEntity::OwnInstance( &pEdictList[i] );
		if (pClass && !FBitSet(pClass->pev->flags, FL_DORMANT))
		{
			if (pClass->m_ParentHandle == 0)
				pClass->SetParent();
			if (pClass->m_ParentHandle != 0)
				RegisterParentedEnt(&pEdictList[i]);
		}
	}

	// Clients have not been initialized yet
	for( int i = 0; i < edictCount; i++ )
	{
		if( pEdictList[i].free )
			continue;

		// Clients aren't necessarily initialized until ClientPutInServer()
		if( (i > 0 && i <= clientMax) || !pEdictList[i].pvPrivateData )
			continue;

		CBaseEntity	*pClass = CBaseEntity::Instance( &pEdictList[i] );
		// Activate this entity if it's got a class & isn't dormant
		if( pClass && !( pClass->pev->flags & FL_DORMANT ) )
		{
			pClass->Activate();
		}
		else
		{
			ALERT( at_console, "Can't instance %s\n", STRING( pEdictList[i].v.classname ) );
		}
	}

	// Link user messages here to make sure first client can get them...
	LinkUserMessages();

	// fix all of the node graph pointers before the game starts.
	if( WorldGraph.m_fGraphPresent && !WorldGraph.m_fGraphPointersSet )
	{
		if( !WorldGraph.FSetGraphPointers() )
		{
			ALERT( at_console, "**Graph pointers were not set!\n" );
		}
		else
		{
			ALERT( at_console, "**Graph Pointers Set!\n" );
		}
	}

	if (g_pGameRules->IsMultiplayer() && IS_DEDICATED_SERVER())
	{
		// No suitable client to send the deprecations to, so just clear them
		g_errorCollector.ClearDeprecations();
	}
}

/*
================
PlayerPreThink

Called every frame before physics are run
================
*/
void PlayerPreThink( edict_t *pEntity )
{
	//ALERT( at_console, "PreThink( %g, frametime %g )\n", gpGlobals->time, gpGlobals->frametime );

	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );

	if( pPlayer )
		pPlayer->PreThink();
}

/*
================
PlayerPostThink

Called every frame after physics are run
================
*/
void PlayerPostThink( edict_t *pEntity )
{
	//ALERT( at_console, "PostThink( %g, frametime %g )\n", gpGlobals->time, gpGlobals->frametime );

	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );

	if( pPlayer )
		pPlayer->PostThink();
}

void ParmsNewLevel()
{
}

void ParmsChangeLevel()
{
	// retrieve the pointer to the save data
	SAVERESTOREDATA *pSaveData = (SAVERESTOREDATA *)gpGlobals->pSaveData;

	if( pSaveData )
		pSaveData->connectionCount = BuildChangeList( pSaveData->levelList, MAX_LEVEL_CONNECTIONS );
}

//
// GLOBALS ASSUMED SET:  g_ulFrameCount
//
void StartFrame()
{
	//ALERT( at_console, "SV_Physics( %g, frametime %g )\n", gpGlobals->time, gpGlobals->frametime );

	if( g_pGameRules )
		g_pGameRules->Think();

	if( g_fGameOver )
		return;

	for (edict_t* pEdict : g_parentedEnts)
	{
		if (pEdict->free)
			continue;

		CBaseEntity *pEntity = CBaseEntity::OwnInstance(pEdict);
		if (!pEntity)
			continue;

		if (pEntity->m_ParentHandle == 0)
			continue;

		pEntity->ProcessChild();
	}

	gpGlobals->teamplay = teamplay.value;
	g_ulFrameCount++;
}

std::set<char> PM_GetPossibleMaterials();

template<typename S, size_t N>
void PrecacheSoundArray(const fixed_vector<S, N>& array)
{
	for (auto it = array.begin(); it != array.end(); ++it)
	{
		::PRECACHE_SOUND(it->c_str());
	}
}

void PrecacheMaterialStepData(const MaterialStepData& data)
{
	PrecacheSoundArray(data.left);
	PrecacheSoundArray(data.right);
}

void PrecacheMaterialData(const MaterialData& data)
{
	PrecacheSoundArray(data.hit.waves);
	PrecacheMaterialStepData(data.step);
}

void ClientPrecache()
{
	entvars_t *pevWorld = VARS(INDEXENT(0));
	CBaseEntity* pWorld = CBaseEntity::Instance(pevWorld);

	// setup precaches always needed

	// PRECACHE_SOUND( "player/pl_jumpland2.wav" );		// UNDONE: play 2x step sound
	// PRECACHE_SOUND( "player/pl_fallpain2.wav" ); // not used

	PRECACHE_SOUND( "common/npc_step1.wav" );		// NPC walk on concrete
	PRECACHE_SOUND( "common/npc_step2.wav" );
	PRECACHE_SOUND( "common/npc_step3.wav" );
	PRECACHE_SOUND( "common/npc_step4.wav" );

	const char defaultMaterial = g_MaterialRegistry.DefaultMaterial();
	const char fleshMaterial = g_MaterialRegistry.FleshMaterial();

	const MaterialData* mDefaultData = g_MaterialRegistry.GetMaterialData(defaultMaterial);
	if (mDefaultData)
	{
		PrecacheMaterialData(*mDefaultData);
	}
	const MaterialData* mFleshData = g_MaterialRegistry.GetMaterialData(fleshMaterial);
	if (mFleshData)
	{
		PrecacheMaterialData(*mFleshData);
	}

	std::set<char> materials = PM_GetPossibleMaterials();
	for (auto it = materials.begin(); it != materials.end(); ++it)
	{
		if (*it == defaultMaterial || *it == fleshMaterial)
			continue; // already precached
		const MaterialData* mData = g_MaterialRegistry.GetMaterialData(*it);
		if (mData)
		{
			PrecacheMaterialData(*mData);
		}
	}

	const MaterialStepData* ladderStepData = g_MaterialRegistry.GetLadderStepData();
	if (ladderStepData)
	{
		PrecacheMaterialStepData(*ladderStepData);
	}

	const MaterialStepData* wadeStepData = g_MaterialRegistry.GetWadeStepData();
	if (wadeStepData)
	{
		PrecacheMaterialStepData(*wadeStepData);
	}

	pWorld->RegisterAndPrecacheSoundScript(materialSparkSoundScript); // hit computer texture

	auto PrecachePlayerSoundScripts = [](CBaseEntity* pWorld)
	{
		pWorld->RegisterAndPrecacheSoundScript(Player::sprayPaintSoundScript);

		pWorld->RegisterAndPrecacheSoundScript(Player::wadeSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::underwaterExhaleSoundScript); // breathe bubbles
		pWorld->RegisterAndPrecacheSoundScript(Player::undrownSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::emergeInhaleSoundScript);

		pWorld->RegisterAndPrecacheSoundScript(Player::trainUseSoundScript);		// use a train

		pWorld->RegisterAndPrecacheSoundScript(Player::flashlightOnSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::flashlightOffSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::nvgOnSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::nvgOffSoundScript);

		pWorld->RegisterAndPrecacheSoundScript(Player::fallBodySplatSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::fallPainSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::jumpSoundScript);

		// player pain sounds
		//PRECACHE_SOUND( "player/pl_pain2.wav" );
		//PRECACHE_SOUND( "player/pl_pain4.wav" );
		pWorld->RegisterAndPrecacheSoundScript(Player::deathSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::deathUnderwaterSoundScript);

		pWorld->RegisterAndPrecacheSoundScript(Player::geigerSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::longjumpSoundScript);

		pWorld->RegisterAndPrecacheSoundScript(Player::antidoteSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::antiradSoundScript);
		pWorld->RegisterAndPrecacheSoundScript(Player::adrenalineSoundScript);
	};

	PrecachePlayerSoundScripts(pWorld);

	for (auto it = g_PlayerTemplateSystem.PlayerTemplatesBegin(); it != g_PlayerTemplateSystem.PlayerTemplatesEnd(); ++it)
	{
		const PlayerTemplate& playerTemplate = it->second;
		if (!playerTemplate.entTemplateName.empty())
		{
			const EntTemplate* entTemplate = g_EntTemplateSystem.GetTemplate(playerTemplate.entTemplateName.c_str());
			if (entTemplate)
			{
				pWorld->SetEntTemplate(MAKE_STRING(playerTemplate.entTemplateName.c_str()));
				PrecachePlayerSoundScripts(pWorld);
				pWorld->SetEntTemplate(iStringNull);

				const char* ownVisualName = entTemplate->OwnVisualName();
				if (ownVisualName)
				{
					const Visual* visual = g_VisualSystem.GetVisual(ownVisualName);
					if (visual && visual->HasDefined(Visual::MODEL_DEFINED))
						PRECACHE_MODEL(visual->model);
				}
			}
		}
	}

	PRECACHE_MODEL( "models/player.mdl" );

	// hud sounds
#if !FEATURE_CLIENTSIDE_HUDSOUND
	PRECACHE_SOUND( "common/wpn_hudoff.wav" );
	PRECACHE_SOUND( "common/wpn_hudon.wav" );
	PRECACHE_SOUND( "common/wpn_moveselect.wav" );
	PRECACHE_SOUND( "common/wpn_select.wav" );
	PRECACHE_SOUND( "common/wpn_denyselect.wav" );
#endif

	if( giPrecacheGrunt )
		UTIL_PrecacheOther( "monster_human_grunt" );
}

/*
===============
GetGameDescription

Returns the descriptive name of this .dll.  E.g., Half-Life, or Team Fortress 2
===============
*/
const char *GetGameDescription()
{
	if( g_pGameRules ) // this function may be called before the world has spawned, and the game rules initialized
		return g_pGameRules->GetGameDescription();
	else
		return "Half-Life";
}

/*
================
Sys_Error

Engine is going to shut down, allows setting a breakpoint in game .dll to catch that occasion
================
*/
void Sys_Error( const char *error_string )
{
	// Default case, do nothing.  MOD AUTHORS:  Add code ( e.g., _asm { int 3 }; here to cause a breakpoint for debugging your game .dlls
}

/*
================
PlayerCustomization

A new player customization has been registered on the server
UNDONE:  This only sets the # of frames of the spray can logo
animation right now.
================
*/
void PlayerCustomization( edict_t *pEntity, customization_t *pCust )
{
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );

	if( !pPlayer )
	{
		ALERT( at_console, "PlayerCustomization:  Couldn't get player!\n" );
		return;
	}

	if( !pCust )
	{
		ALERT( at_console, "PlayerCustomization:  NULL customization!\n" );
		return;
	}

	switch( pCust->resource.type )
	{
	case t_decal:
		pPlayer->SetCustomDecalFrames( pCust->nUserData2 ); // Second int is max # of frames.
		break;
	case t_sound:
	case t_skin:
	case t_model:
		// Ignore for now.
		break;
	default:
		ALERT( at_console, "PlayerCustomization:  Unknown customization type!\n" );
		break;
	}
}

/*
================
SpectatorConnect

A spectator has joined the game
================
*/
void SpectatorConnect( edict_t *pEntity )
{
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if( pPlayer )
		pPlayer->SpectatorConnect();
}

/*
================
SpectatorConnect

A spectator has left the game
================
*/
void SpectatorDisconnect( edict_t *pEntity )
{
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if( pPlayer )
		pPlayer->SpectatorDisconnect();
}

/*
================
SpectatorConnect

A spectator has sent a usercmd
================
*/
void SpectatorThink( edict_t *pEntity )
{
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if( pPlayer )
		pPlayer->SpectatorThink();
}

////////////////////////////////////////////////////////
// PAS and PVS routines for client messaging
//

/*
================
SetupVisibility

A client can have a separate "view entity" indicating that his/her view should depend on the origin of that
view entity.  If that's the case, then pViewEntity will be non-NULL and will be used.  Otherwise, the current
entity's origin is used.  Either is offset by the view_ofs to get the eye position.

From the eye position, we set up the PAS and PVS to use for filtering network messages to the client.  At this point, we could
 override the actual PAS or PVS values, or use a different origin.

NOTE:  Do not cache the values of pas and pvs, as they depend on reusable memory in the engine, they are only good for this one frame
================
*/
void SetupVisibility( edict_t *pViewEntity, edict_t *pClient, unsigned char **pvs, unsigned char **pas )
{
	Vector org;
	edict_t *pView = pClient;

	// Find the client's PVS
	if( pViewEntity )
	{
		pView = pViewEntity;
	}

	const int clientIndex = ENTINDEX(pClient) - 1;
	g_PlayerFullyInitialized[clientIndex] = true;

	if( pClient->v.flags & FL_PROXY )
	{
		*pvs = NULL;	// the spectator proxy sees
		*pas = NULL;	// and hears everything
		return;
	}

	org = pView->v.origin + pView->v.view_ofs;
	if( pView->v.flags & FL_DUCKING )
	{
		org += ( VEC_HULL_MIN - VEC_DUCK_HULL_MIN );
	}

	*pvs = ENGINE_SET_PVS( org );
	*pas = ENGINE_SET_PAS( org );
}

#include "entity_state.h"

/*
AddToFullPack

Return 1 if the entity state has been filled in for the ent and the entity will be propagated to the client, 0 otherwise

state is the server maintained copy of the state info that is transmitted to the client
a MOD could alter values copied into state to send the "host" a different look for a particular entity update, etc.
e and ent are the entity that is being added to the update, if 1 is returned
host is the player's edict of the player whom we are sending the update to
player is 1 if the ent/e is a player and 0 otherwise
pSet is either the PAS or PVS that we previous set up.  We can use it to ask the engine to filter the entity against the PAS or PVS.
we could also use the pas/ pvs that we set in SetupVisibility, if we wanted to.  Caching the value is valid in that case, but still only for the current frame
*/
int AddToFullPack( struct entity_state_s *state, int e, edict_t *ent, edict_t *host, int hostflags, int player, unsigned char *pSet )
{
	int i;
	CBaseEntity* pEntity = (CBaseEntity*)GET_PRIVATE(ent);

	// don't send if flagged for NODRAW and it's not the host getting the message
	if( ( ent->v.effects & EF_NODRAW ) && ( ent != host ) )
		return 0;

	// Ignore ents without valid / visible models
	if( !ent->v.modelindex || !STRING( ent->v.model ) )
		return 0;

	// Don't send spectators to other players
	if( ( ent->v.flags & FL_SPECTATOR ) && ( ent != host ) )
	{
		return 0;
	}

	// Ignore if not the host and not touching a PVS/PAS leaf
	// If pSet is NULL, then the test will always succeed and the entity will be added to the update
	if( ent != host )
	{
		if( !ENGINE_CHECK_VISIBILITY( (const struct edict_s *)ent, pSet ) )
		{
			if (!(pEntity->m_EFlags & EFLAG_ALWAYS_SEND) && !pEntity->MustAddToFullPack(pSet))
			{
				return 0;
			}
		}
	}

	// Don't send entity to local client if the client says it's predicting the entity itself.
	if( ent->v.flags & FL_SKIPLOCALHOST )
	{
		if( hostflags & 4 )
			return 0; // it's a portal pass

		if( ( hostflags & 1 ) && ( ent->v.owner == host ) )
			return 0;
	}

	if( host->v.groupinfo )
	{
		UTIL_SetGroupTrace( host->v.groupinfo, GROUP_OP_AND );

		// Should always be set, of course
		if( ent->v.groupinfo )
		{
			if( g_groupop == GROUP_OP_AND )
			{
				if( !( ent->v.groupinfo & host->v.groupinfo ) )
					return 0;
			}
			else if( g_groupop == GROUP_OP_NAND )
			{
				if( ent->v.groupinfo & host->v.groupinfo )
					return 0;
			}
		}

		UTIL_UnsetGroupTrace();
	}

	memset( state, 0, sizeof(*state) );

	// Assign index so we can track this entity from frame to frame and
	//  delta from it.
	state->number = e;
	state->entityType = ENTITY_NORMAL;

	// Flag custom entities.
	if( ent->v.flags & FL_CUSTOMENTITY )
	{
		state->entityType = ENTITY_BEAM;
	}

	//
	// Copy state data
	//

	// Round animtime to nearest millisecond
	state->animtime = (int)( 1000.0f * ent->v.animtime ) / 1000.0f;

	memcpy( state->origin, ent->v.origin, 3 * sizeof(float) );
	memcpy( state->angles, ent->v.angles, 3 * sizeof(float) );
	memcpy( state->mins, ent->v.mins, 3 * sizeof(float) );
	memcpy( state->maxs, ent->v.maxs, 3 * sizeof(float) );

	memcpy( state->startpos, ent->v.startpos, 3 * sizeof(float) );
	memcpy( state->endpos, ent->v.endpos, 3 * sizeof(float) );
	memcpy( state->velocity, ent->v.velocity, 3 * sizeof(float) );

	state->impacttime = ent->v.impacttime;
	state->starttime = ent->v.starttime;

	state->modelindex = ent->v.modelindex;

	state->frame = ent->v.frame;

	state->skin = ent->v.skin;
	state->effects = ent->v.effects;

	// This non-player entity is being moved by the game .dll and not the physics simulation system
	//  make sure that we interpolate it's position on the client if it moves
#if 0
	if( !player &&
		 ent->v.animtime &&
		 ent->v.velocity[0] == 0 &&
		 ent->v.velocity[1] == 0 &&
		 ent->v.velocity[2] == 0 )
	{
		state->eflags |= EFLAG_SLERP;
	}
#else
	if(ent->v.flags & FL_FLY )
		state->eflags |= EFLAG_SLERP;
	else state->eflags &= ~EFLAG_SLERP;

	if (pEntity)
		state->eflags |= pEntity->m_EFlags;
#endif

	state->scale		= ent->v.scale;
	state->solid		= ent->v.solid;
	state->colormap		= ent->v.colormap;

	state->movetype		= ent->v.movetype;
	state->sequence		= ent->v.sequence;
	state->framerate	= ent->v.framerate;
	state->body		= ent->v.body;

	for( i = 0; i < 4; i++ )
	{
		state->controller[i] = ent->v.controller[i];
	}

	for( i = 0; i < 2; i++ )
	{
		state->blending[i] = ent->v.blending[i];
	}

	state->rendermode	= ent->v.rendermode;
	state->renderamt	= (int)ent->v.renderamt;
	state->renderfx		= ent->v.renderfx;
	state->rendercolor.r	= (byte)ent->v.rendercolor.x;
	state->rendercolor.g	= (byte)ent->v.rendercolor.y;
	state->rendercolor.b	= (byte)ent->v.rendercolor.z;

	state->aiment = 0;
	if( ent->v.aiment )
	{
		state->aiment = ENTINDEX( ent->v.aiment );
	}

	state->owner = 0;
	if( ent->v.owner )
	{
		int owner = ENTINDEX( ent->v.owner );

		// Only care if owned by a player
		if( owner >= 1 && owner <= gpGlobals->maxClients )
		{
			state->owner = owner;
		}
	}

	state->onground = 0;
	if( ent->v.groundentity )
	{
		state->onground = ENTINDEX( ent->v.groundentity );
	}

	// HACK:  Somewhat...
	// Class is overridden for non-players to signify a breakable glass object ( sort of a class? )
	if( !player )
	{
		state->playerclass  = ent->v.playerclass;
	}

	// Special stuff for players only
	if( player )
	{
		memcpy( state->basevelocity, ent->v.basevelocity, 3 * sizeof(float) );

		state->weaponmodel	= MODEL_INDEX( STRING( ent->v.weaponmodel ) );
		state->gaitsequence	= ent->v.gaitsequence;
		state->spectator	= ent->v.flags & FL_SPECTATOR;
		state->friction		= ent->v.friction;

		state->gravity		= ent->v.gravity;
		//state->team		= ent->v.team;

		state->usehull		= ( ent->v.flags & FL_DUCKING ) ? 1 : 0;
		state->health		= (int)ent->v.health;
	}

	if( pEntity && pEntity->HasFlesh() )
	{
		SetBits( state->eflags, EFLAG_FLESH_SOUND );
	}

	return 1;
}

// defaults for clientinfo messages
#define	DEFAULT_VIEWHEIGHT	28

/*
===================
CreateBaseline

Creates baselines used for network encoding, especially for player data since players are not spawned until connect time.
===================
*/
void CreateBaseline( int player, int eindex, struct entity_state_s *baseline, struct edict_s *entity, int playermodelindex, Vector* player_mins, Vector* player_maxs )
{
	baseline->origin		= entity->v.origin;
	baseline->angles		= entity->v.angles;
	baseline->frame			= entity->v.frame;
	baseline->skin			= (short)entity->v.skin;

	// render information
	baseline->rendermode		= (byte)entity->v.rendermode;
	baseline->renderamt		= (byte)entity->v.renderamt;
	baseline->rendercolor.r		= (byte)entity->v.rendercolor.x;
	baseline->rendercolor.g		= (byte)entity->v.rendercolor.y;
	baseline->rendercolor.b		= (byte)entity->v.rendercolor.z;
	baseline->renderfx		= (byte)entity->v.renderfx;

	if( player )
	{
		baseline->mins		= *player_mins;
		baseline->maxs		= *player_maxs;

		baseline->colormap	= eindex;
		baseline->modelindex	= playermodelindex;
		baseline->friction	= 1.0;
		baseline->movetype	= MOVETYPE_WALK;

		baseline->scale		= entity->v.scale;
		baseline->solid		= SOLID_SLIDEBOX;
		baseline->framerate	= 1.0;
		baseline->gravity	= 1.0;

	}
	else
	{
		baseline->mins		= entity->v.mins;
		baseline->maxs		= entity->v.maxs;

		baseline->colormap	= 0;
		baseline->modelindex	= entity->v.modelindex;//SV_ModelIndex(pr_strings + entity->v.model);
		baseline->movetype	= entity->v.movetype;

		baseline->scale		= entity->v.scale;
		baseline->solid		= entity->v.solid;
		baseline->framerate	= entity->v.framerate;
		baseline->gravity	= entity->v.gravity;
	}
}

typedef struct
{
	char name[32];
	int field;
} entity_field_alias_t;

#define FIELD_ORIGIN0			0
#define FIELD_ORIGIN1			1
#define FIELD_ORIGIN2			2
#define FIELD_ANGLES0			3
#define FIELD_ANGLES1			4
#define FIELD_ANGLES2			5

static entity_field_alias_t entity_field_alias[] =
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
	{ "angles[0]",			0 },
	{ "angles[1]",			0 },
	{ "angles[2]",			0 },
};

void Entity_FieldInit( struct delta_s *pFields )
{
	entity_field_alias[FIELD_ORIGIN0].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ORIGIN0].name );
	entity_field_alias[FIELD_ORIGIN1].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ORIGIN1].name );
	entity_field_alias[FIELD_ORIGIN2].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ORIGIN2].name );
	entity_field_alias[FIELD_ANGLES0].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ANGLES0].name );
	entity_field_alias[FIELD_ANGLES1].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ANGLES1].name );
	entity_field_alias[FIELD_ANGLES2].field		= DELTA_FINDFIELD( pFields, entity_field_alias[FIELD_ANGLES2].name );
}

/*
==================
Entity_Encode

Callback for sending entity_state_t info over network.
FIXME:  Move to script
==================
*/
void Entity_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int localplayer = 0;
	static int initialized = 0;

	if( !initialized )
	{
		Entity_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	// Never send origin to local player, it's sent with more resolution in clientdata_t structure
	localplayer = ( t->number - 1 ) == ENGINE_CURRENT_PLAYER();
	if( localplayer )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN0].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN1].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN2].field );
	}

	if( ( t->impacttime != 0 ) && ( t->starttime != 0 ) )
	{
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN0].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN1].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN2].field );

		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ANGLES0].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ANGLES1].field );
		DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ANGLES2].field );
	}

	if( ( t->movetype == MOVETYPE_FOLLOW ) &&
		( t->aiment != 0 ) )
	{
		if ((t->eflags & EFLAG_PREVENT_ORIGIN_UNSETTING) == 0)
		{
			DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN0].field );
			DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN1].field );
			DELTA_UNSETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN2].field );
		}
	}
	else if( t->aiment != f->aiment )
	{
		DELTA_SETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN0].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN1].field );
		DELTA_SETBYINDEX( pFields, entity_field_alias[FIELD_ORIGIN2].field );
	}
}

static entity_field_alias_t player_field_alias[] =
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
};

void Player_FieldInit( struct delta_s *pFields )
{
	player_field_alias[FIELD_ORIGIN0].field		= DELTA_FINDFIELD( pFields, player_field_alias[FIELD_ORIGIN0].name );
	player_field_alias[FIELD_ORIGIN1].field		= DELTA_FINDFIELD( pFields, player_field_alias[FIELD_ORIGIN1].name );
	player_field_alias[FIELD_ORIGIN2].field		= DELTA_FINDFIELD( pFields, player_field_alias[FIELD_ORIGIN2].name );
}

/*
==================
Player_Encode

Callback for sending entity_state_t for players info over network.
==================
*/
void Player_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int localplayer = 0;
	static int initialized = 0;

	if( !initialized )
	{
		Player_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	// Never send origin to local player, it's sent with more resolution in clientdata_t structure
	localplayer = ( t->number - 1 ) == ENGINE_CURRENT_PLAYER();
	if( localplayer )
	{
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN0].field );
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN1].field );
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN2].field );
	}

	if( ( t->movetype == MOVETYPE_FOLLOW ) &&
		 ( t->aiment != 0 ) )
	{
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN0].field );
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN1].field );
		DELTA_UNSETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN2].field );
	}
	else if( t->aiment != f->aiment )
	{
		DELTA_SETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN0].field );
		DELTA_SETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN1].field );
		DELTA_SETBYINDEX( pFields, player_field_alias[FIELD_ORIGIN2].field );
	}
}

#define CUSTOMFIELD_ORIGIN0			0
#define CUSTOMFIELD_ORIGIN1			1
#define CUSTOMFIELD_ORIGIN2			2
#define CUSTOMFIELD_ANGLES0			3
#define CUSTOMFIELD_ANGLES1			4
#define CUSTOMFIELD_ANGLES2			5
#define CUSTOMFIELD_SKIN			6
#define CUSTOMFIELD_SEQUENCE			7
#define CUSTOMFIELD_ANIMTIME			8

entity_field_alias_t custom_entity_field_alias[] =
{
	{ "origin[0]",			0 },
	{ "origin[1]",			0 },
	{ "origin[2]",			0 },
	{ "angles[0]",			0 },
	{ "angles[1]",			0 },
	{ "angles[2]",			0 },
	{ "skin",			0 },
	{ "sequence",			0 },
	{ "animtime",			0 },
};

void Custom_Entity_FieldInit( struct delta_s *pFields )
{
	custom_entity_field_alias[CUSTOMFIELD_ORIGIN0].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN0].name );
	custom_entity_field_alias[CUSTOMFIELD_ORIGIN1].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN1].name );
	custom_entity_field_alias[CUSTOMFIELD_ORIGIN2].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN2].name );
	custom_entity_field_alias[CUSTOMFIELD_ANGLES0].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES0].name );
	custom_entity_field_alias[CUSTOMFIELD_ANGLES1].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES1].name );
	custom_entity_field_alias[CUSTOMFIELD_ANGLES2].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES2].name );
	custom_entity_field_alias[CUSTOMFIELD_SKIN].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_SKIN].name );
	custom_entity_field_alias[CUSTOMFIELD_SEQUENCE].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_SEQUENCE].name );
	custom_entity_field_alias[CUSTOMFIELD_ANIMTIME].field = DELTA_FINDFIELD( pFields, custom_entity_field_alias[CUSTOMFIELD_ANIMTIME].name );
}

/*
==================
Custom_Encode

Callback for sending entity_state_t info ( for custom entities ) over network.
FIXME:  Move to script
==================
*/
void Custom_Encode( struct delta_s *pFields, const unsigned char *from, const unsigned char *to )
{
	entity_state_t *f, *t;
	int beamType;
	static int initialized = 0;

	if( !initialized )
	{
		Custom_Entity_FieldInit( pFields );
		initialized = 1;
	}

	f = (entity_state_t *)from;
	t = (entity_state_t *)to;

	beamType = t->rendermode & 0x0f;

	if( beamType != BEAM_POINTS && beamType != BEAM_ENTPOINT )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN0].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN1].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ORIGIN2].field );
	}

	if( beamType != BEAM_POINTS )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES0].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES1].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ANGLES2].field );
	}

	if( beamType != BEAM_ENTS && beamType != BEAM_ENTPOINT )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_SKIN].field );
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_SEQUENCE].field );
	}

	// animtime is compared by rounding first
	// see if we really shouldn't actually send it
	if( (int)f->animtime == (int)t->animtime )
	{
		DELTA_UNSETBYINDEX( pFields, custom_entity_field_alias[CUSTOMFIELD_ANIMTIME].field );
	}
}

/*
=================
RegisterEncoders

Allows game .dll to override network encoding of certain types of entities and tweak values, etc.
=================
*/
void RegisterEncoders()
{
	DELTA_ADDENCODER( "Entity_Encode", Entity_Encode );
	DELTA_ADDENCODER( "Custom_Encode", Custom_Encode );
	DELTA_ADDENCODER( "Player_Encode", Player_Encode );
}

int GetWeaponData( struct edict_s *player, struct weapon_data_s *info )
{
	memset( info, 0, MAX_WEAPONS * sizeof(weapon_data_t) );
#if CLIENT_WEAPONS
	int i;
	weapon_data_t *item;
	entvars_t *pev = &player->v;
	CBasePlayer *pl = (CBasePlayer *)CBasePlayer::Instance( pev );

	if( !pl )
		return 1;

	// go through all of the weapons and make a list of the ones to pack
	for( i = 0; i < MAX_WEAPONS; i++ )
	{
		// there's a weapon here. Should I pack it?
		CBasePlayerWeapon *pPlayerItem = pl->m_rgpPlayerWeapons[i];

		if( pPlayerItem )
		{
			CBasePlayerWeapon *gun = pPlayerItem;
			if( gun && gun->UseDecrement() )
			{
				int weaponId = gun->WeaponId();

				if( weaponId >= 0 && weaponId < MAX_WEAPONS )
				{
					item = &info[weaponId];

					item->m_iId			= weaponId;
					item->m_iClip			= gun->m_iClip;

					item->m_flTimeWeaponIdle	= Q_max( gun->m_flTimeWeaponIdle, -0.001f );
					item->m_flNextPrimaryAttack	= Q_max( gun->m_flNextPrimaryAttack, -0.001f );
					item->m_flNextSecondaryAttack	= Q_max( gun->m_flNextSecondaryAttack, -0.001f );
					item->m_fInReload		= gun->m_fInReload;
					item->m_fInSpecialReload	= gun->m_fInSpecialReload;
					item->m_flNextReload	= Q_max( gun->m_flNextReloadSubstitute, -0.001f );
					item->fuser1			= Q_max( gun->pev->fuser1, -0.001f );
					gun->GetWeaponData(*item);

					//item->m_flPumpTime		= max( gun->m_flPumpTime, -0.001 );
				}
			}
		}
	}
#endif
	return 1;
}

/*
=================
UpdateClientData

Data sent to current client only
engine sets cd to 0 before calling.
=================
*/
void UpdateClientData( const struct edict_s *ent, int sendweapons, struct clientdata_s *cd )
{
	if( !ent || !ent->pvPrivateData )
		return;
	entvars_t *pev = (entvars_t *)&ent->v;
	CBasePlayer *pl = (CBasePlayer *)( CBasePlayer::Instance( pev ) );
	entvars_t *pevOrg = NULL;

	// if user is spectating different player in First person, override some vars
	if( pl && pl->pev->iuser1 == OBS_IN_EYE )
	{
		if( pl->m_hObserverTarget )
		{
			pevOrg = pev;
			pev = pl->m_hObserverTarget->pev;
			pl = (CBasePlayer *)(CBasePlayer::Instance( pev ) );
		}
	}

	cd->flags		= pev->flags;
	cd->health		= pev->health;

	cd->viewmodel		= MODEL_INDEX( STRING( pev->viewmodel ) );

	cd->waterlevel		= pev->waterlevel;
	cd->watertype		= pev->watertype;
	cd->weapons		= pev->weapons;

	// Vectors
	cd->origin		= pev->origin;
	cd->velocity		= pev->velocity;
	cd->view_ofs		= pev->view_ofs;
	cd->punchangle		= pev->punchangle;

	cd->bInDuck		= pev->bInDuck;
	cd->flTimeStepSound	= pev->flTimeStepSound;
	cd->flDuckTime		= pev->flDuckTime;
	cd->flSwimTime		= pev->flSwimTime;
	cd->waterjumptime	= pev->teleport_time;

	strcpy( cd->physinfo, ENGINE_GETPHYSINFO( ent ) );

	cd->maxspeed		= pev->maxspeed;
	cd->fov			= pev->fov;
	cd->weaponanim		= pev->weaponanim;

	cd->pushmsec		= pev->pushmsec;

	// Spectator mode
	if( pevOrg != NULL )
	{
		// don't use spec vars from chased player
		cd->iuser1		= pevOrg->iuser1;
		cd->iuser2		= pevOrg->iuser2;
	}
	else
	{
		cd->iuser1		= pev->iuser1;
		cd->iuser2		= pev->iuser2;
	}
#if CLIENT_WEAPONS
	if( sendweapons )
	{
		if( pl )
		{
			cd->m_flNextAttack = pl->m_flNextAttack;
			cd->fuser2 = pl->m_flNextAmmoBurn;
			cd->fuser3 = pl->m_flAmmoStartCharge;

			if( pl->m_pActiveItem )
			{
				CBasePlayerWeapon *gun = pl->m_pActiveItem;
				if( gun && gun->UseDecrement() )
				{
					cd->m_iId = gun->WeaponId();

					cd->vuser3.z = gun->m_iSecondaryAmmoType;
					cd->vuser4.x = gun->m_iPrimaryAmmoType;
					cd->vuser4.y = pl->m_rgAmmo[gun->m_iPrimaryAmmoType];
					cd->vuser4.z = pl->m_rgAmmo[gun->m_iSecondaryAmmoType];
				}
			}
		}
	}
	if (pl)
		cd->vuser2.x = pl->m_suppressedCapabilities;
#endif
}

/*
=================
CmdStart

We're about to run this usercmd for the specified player.  We can set up groupinfo and masking here, etc.
This is the time to examine the usercmd for anything extra.  This call happens even if think does not.
=================
*/
void CmdStart( const edict_t *player, const struct usercmd_s *cmd, unsigned int random_seed )
{
	entvars_t *pev = (entvars_t *)&player->v;
	CBasePlayer *pl = (CBasePlayer *)CBasePlayer::Instance( pev );

	if( !pl )
		return;

	if( pl->pev->groupinfo != 0 )
	{
		UTIL_SetGroupTrace( pl->pev->groupinfo, GROUP_OP_AND );
	}

	pl->random_seed = random_seed;
}

/*
=================
CmdEnd

Each cmdstart is exactly matched with a cmd end, clean up any group trace flags, etc. here
=================
*/
void CmdEnd( const edict_t *player )
{
	entvars_t *pev = (entvars_t *)&player->v;
	CBasePlayer *pl = (CBasePlayer *)CBasePlayer::Instance( pev );

	if( !pl )
		return;
	if( pl->pev->groupinfo != 0 )
	{
		UTIL_UnsetGroupTrace();
	}
}

/*
================================
ConnectionlessPacket

 Return 1 if the packet is valid.  Set response_buffer_size if you want to send a response packet.  Incoming, it holds the max
  size of the response_buffer, so you must zero it out if you choose not to respond.
================================
*/
int ConnectionlessPacket( const struct netadr_s *net_from, const char *args, char *response_buffer, int *response_buffer_size )
{
	// Parse stuff from args
	//int max_buffer_size = *response_buffer_size;

	// Zero it out since we aren't going to respond.
	// If we wanted to response, we'd write data into response_buffer
	*response_buffer_size = 0;

	// Since we don't listen for anything here, just respond that it's a bogus message
	// If we didn't reject the message, we'd return 1 for success instead.
	return 0;
}

/*
================================
GetHullBounds

  Engine calls this to enumerate player collision hulls, for prediction.  Return 0 if the hullnumber doesn't exist.
================================
*/
int GetHullBounds( int hullnumber, float *mins, float *maxs )
{
	int iret = 0;

	switch( hullnumber )
	{
	case 0:				// Normal player
		VEC_HULL_MIN.CopyToArray(mins);
		VEC_HULL_MAX.CopyToArray(maxs);
		iret = 1;
		break;
	case 1:				// Crouched player
		VEC_DUCK_HULL_MIN.CopyToArray(mins);
		VEC_DUCK_HULL_MAX.CopyToArray(maxs);
		iret = 1;
		break;
	case 2:				// Point based hull
		Vector( 0, 0, 0 ).CopyToArray(mins);
		Vector( 0, 0, 0 ).CopyToArray(maxs);
		iret = 1;
		break;
	}

	return iret;
}

/*
================================
CreateInstancedBaselines

Create pseudo-baselines for items that aren't placed in the map at spawn time, but which are likely
to be created during play ( e.g., grenades, ammo packs, projectiles, corpses, etc. )
================================
*/
void CreateInstancedBaselines()
{
	/*int iret = 0;
	entity_state_t state;

	memset( &state, 0, sizeof(state) );*/

	// Create any additional baselines here for things like grendates, etc.
	// iret = ENGINE_INSTANCE_BASELINE( pc->pev->classname, &state );

	// Destroy objects.
	//UTIL_Remove( pc );
}

/*
================================
InconsistentFile

One of the ENGINE_FORCE_UNMODIFIED files failed the consistency check for the specified player
 Return 0 to allow the client to continue, 1 to force immediate disconnection ( with an optional disconnect message of up to 256 characters )
================================
*/
int InconsistentFile( const edict_t *player, const char *filename, char *disconnect_message )
{
	// Server doesn't care?
	if( CVAR_GET_FLOAT( "mp_consistency" ) != 1.0f )
		return 0;

	// Default behavior is to kick the player
	sprintf( disconnect_message, "Server is enforcing file consistency for %s\n", filename );

	// Kick now with specified disconnect message.
	return 1;
}

/*
================================
AllowLagCompensation

 The game .dll should return 1 if lag compensation should be allowed ( could also just set
  the sv_unlag cvar.
 Most games right now should return 0, until client-side weapon prediction code is written
  and tested for them ( note you can predict weapons, but not do lag compensation, too,
  if you want.
================================
*/
int AllowLagCompensation()
{
	return 1;
}
