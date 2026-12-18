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
#pragma once
#if !defined(ITEMS_H)
#define ITEMS_H

#include "cbase.h"

#define SF_ITEM_WAIT_FOR_FALL 0x80000000

class CPickup : public CBaseDelay
{
public:
	void KeyValue( KeyValueData* pkvd ) override;
	int ObjectCaps() override;
	void SetObjectCollisionBox() override;

	bool IsPickableByTouch();
	bool IsPickableByUse();

	void EXPORT FallThink();

	optional<bool> HandleSupply(CBasePlayer* pPlayer);

	virtual Vector MyRespawnSpot() = 0;
	virtual float MyRespawnTime() = 0;

	CBaseEntity *Respawn() override;
	void EXPORT Materialize();
	virtual void OnMaterialize() = 0;

	bool IsLockedByMaster() override;
	bool CanShowObjectHint() override;
	bool IsUsefulToDisplayHint(CBaseEntity* pPlayer) override;

	Vector DefaultMinHullSize() override { return VEC_ITEM_HULL_MIN; }
	Vector DefaultMaxHullSize() override { return VEC_ITEM_HULL_MAX; }

	int Save(CSave &save) override;
	int Restore(CRestore &restore) override;
	static  TYPEDESCRIPTION m_SaveData[];

	string_t m_sMaster;
};

class CItem : public CPickup
{
public:
	void Spawn() override;
	void EXPORT ItemTouch( CBaseEntity *pOther );
	virtual bool MyTouch( CBasePlayer *pPlayer )
	{
		return false;
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void TouchOrUse( CBaseEntity* pOther );
	void NotifyPickup(CBasePlayer* pPlayer, string_t defaultPickup);

	Vector MyRespawnSpot() override;
	float MyRespawnTime() override;
	void OnMaterialize() override;

	void PrepareAsAmmoEnt(int amount) override;
	void DropAsAmmoEnt(int amount) override;
};
#endif // ITEMS_H
