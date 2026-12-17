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
//			
//  hud.h
//
// class CHud declaration
//
// CHud handles the message, calculation, and drawing the HUD
//
#pragma once
#if !defined(HUD_H)
#define HUD_H

#include <cstdint>
#include "mod_features.h"

#define FOG_LIMIT 30000

#define RGB_YELLOWISH 0x00FFA000 //255,160,0
#define RGB_REDISH 0x00FF1010 //255,16,16
#define RGB_GREENISH 0x0000A000 //0,160,0

#if FEATURE_OPFOR_SPECIFIC
#define RGB_HUD_DEFAULT RGB_GREENISH
#else
#define RGB_HUD_DEFAULT RGB_YELLOWISH
#endif

#define RGB_HUD_NOSUIT 0x00CCCCCC

#include "wrect.h"
#include "cl_dll.h"
#include "ammo.h"
#include "dlight.h"
#include "fake_mirror.h"
#include "template_property_types.h"
#include "fixed_vector.h"

#include "hud_renderer.h"
#include "followers_hud.h"
#include "inventory_hud.h"
#include "objecthint_manager.h"
#include "message_strings.h"
#include "window_geometry.h"
#include "displaynames.h"
#include "journal_config.h"

#include <array>
#include <vector>
#include <string>

#include "cvardef.h"

#define DHN_DRAWZERO 1
#define DHN_2DIGITS  2
#define DHN_3DIGITS  4
#define DHN_4DIGITS  8
#define MIN_ALPHA	 100	

#define		HUDELEM_ACTIVE	1

enum 
{ 
	MAX_PLAYERS = 64,
	MAX_TEAMS = 64,
	MAX_TEAM_NAME = 16
};

typedef struct cvar_s cvar_t;

#define HUD_ACTIVE	1
#define HUD_INTERMISSION 2

#define MAX_PLAYER_NAME_LENGTH		32

#define	MAX_MOTD_LENGTH				1536

#define MAX_SERVERNAME_LENGTH	64
#define MAX_TEAMNAME_SIZE 32

//
//-----------------------------------------------------
//
class CHudBase
{
public:
	int   m_type;
	int	  m_iFlags; // active, moving, 
	virtual		~CHudBase() {}
	virtual int Init() { return 0; }
	virtual int VidInit() { return 0; }
	virtual int Draw( float flTime ) { return 0; }
	virtual void Think() { return; }
	virtual void Reset() { return; }
	virtual void InitHUDData() {}		// called every time a server is connected to
};

struct HUDLIST
{
	CHudBase	*p;
	HUDLIST		*pNext;
};

//
//-----------------------------------------------------
#include "voice_status.h" // base voice handling class
#include "hud_spectator.h"

//
//-----------------------------------------------------
//
class CHudAmmo : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Think() override;
	void Reset() override;
	int SpriteIndexForSlot(int iSlot);
	int DrawWList( float flTime );
	void DrawFillBucket(int x, int y, int r, int g, int b, int a);
	int MsgFunc_CurWeapon( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_AmmoList( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_WeaponList( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_AmmoX( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_AmmoPickup( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_WeapPickup( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_ItemPickup( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_HideWeapon( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_AddFollower( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_UpdFollower( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_DelFollower( const char *pszName, int iSize, void *pbuf );

	void SlotInput( int iSlot );
	void _cdecl UserCmd_Slot1();
	void _cdecl UserCmd_Slot2();
	void _cdecl UserCmd_Slot3();
	void _cdecl UserCmd_Slot4();
	void _cdecl UserCmd_Slot5();
	void _cdecl UserCmd_Slot6();
	void _cdecl UserCmd_Slot7();
	void _cdecl UserCmd_Slot8();
	void _cdecl UserCmd_Slot9();
	void _cdecl UserCmd_Slot10();
	void _cdecl UserCmd_Close();
	void _cdecl UserCmd_NextWeapon();
	void _cdecl UserCmd_PrevWeapon();

	WEAPON *GetWeapon() {
		return m_pWeapon;
	}

	float DrawHistoryTime();
	bool FastSwitchEnabled();

private:
	float m_fFade;
	WEAPON *m_pWeapon;
	int m_HUD_bucket0;
	int m_HUD_selection;
	int m_HUD_buckets[WEAPON_SLOTS_HARDLIMIT];
	int m_HUD_bucket_none;
	int m_HUD_bucketSlot;
	int m_HUD_divider;

	cvar_t* m_pCvarDrawHistoryTime;
	cvar_t* m_pCvarHudFastSwitch;
};

//
//-----------------------------------------------------
//
class CHudAmmoSecondary : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	void Reset() override;
	int Draw(float flTime) override;

	int MsgFunc_SecAmmoVal( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_SecAmmoIcon( const char *pszName, int iSize, void *pbuf );

private:
	enum {
		MAX_SEC_AMMO_VALUES = 4
	};

	int m_HUD_ammoicon; // sprite indices
	int m_iAmmoAmounts[MAX_SEC_AMMO_VALUES];
	float m_fFade;
};


#include "health.h"


#define FADE_TIME 100


//
//-----------------------------------------------------
//
class CHudGeiger: public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Think() override;
	int MsgFunc_Geiger( const char *pszName, int iSize, void *pbuf );
	
private:
	int m_iGeigerRange;
};

//
//-----------------------------------------------------
//
class CHudTrain : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	int MsgFunc_Train( const char *pszName, int iSize, void *pbuf );

private:
	HSPRITE m_hSprite;
	int m_iPos;
};

class CHudMOTD : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Reset() override;

	bool HandleMOTDMessage( const char *pszName, int iSize, void *pbuf );
	int MaxTextWidth();

	bool HandleKeyDown(int keynum);
	void ScrollUp();
	void ScrollDown();
	void PageUp();
	void PageDown();

	bool m_bShow;

	char m_szMOTD[MAX_MOTD_LENGTH];
	std::vector<std::pair<int, int>> m_lineOffsets;
protected:
	static int MOTD_DISPLAY_TIME;

	int m_iMaxLength;
	int m_iMaxRowsPerWindow;
	int m_scrollLines;
};

class CHudErrorCollection : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	void Reset() override;
	int Draw(float flTime) override;
	int MsgFunc_ParseErrors( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_Deprecation( const char *pszName, int iSize, void *pbuf );
	void SetClientErrors(const std::string& str);

private:
	int DrawMultiLineString(const char* str, int xpos, int ypos, int xmax, const int LineHeight);

	std::string m_clientErrorString;
	std::string m_serverErrorString;
	std::vector<std::string> m_deprecationMessages;

	cvar_t* m_pCvarShowDeprecations;
};

struct CaptionProfile_t
{
	char firstLetter;
	char secondLetter;
	int r, g, b;
};

struct Caption_t
{
	Caption_t();
	Caption_t(const char* captionName);
	char name[32];
	const CaptionProfile_t* profile;
	std::string message;
	float delay;
	float duration;
};

#define SUB_MAX_LINES 5

struct Subtitle_t
{
	const Caption_t* caption;
	int lineOffsets[SUB_MAX_LINES];
	int lineEndOffsets[SUB_MAX_LINES];
	int r, g, b;
	float timeLeft;
	float timeBeforeStart;
	int lineCount;
	bool radio;
};

class CHudCaption : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	void Update(float flTime, float flTimeDelta);
	int Draw(float flTime) override;
	void Reset() override;

	int MsgFunc_Caption( const char *pszName, int iSize, void *pbuf );
	void AddSubtitle(const Subtitle_t& sub);
	void CalculateLineOffsets(Subtitle_t& sub);
	void RecalculateLineOffsets();

	void UserCmd_DumpCaptions();

	bool ParseCaptionsProfilesFile();
	bool ParseCaptionsFile();
	const Caption_t* CaptionLookup(const char* name);

protected:
	bool ParseFloatParameter(char* pfile, int& currentTokenStart, unsigned int& tokenLength, Caption_t &caption);

	CaptionProfile_t *CaptionProfileLookup(char firstLetter, char secondLetter);

	CaptionProfile_t defaultProfile;
	std::vector<CaptionProfile_t> profiles;
	Caption_t defaultCaption;
	std::vector<Caption_t> captions;

	Subtitle_t subtitles[4];
	int sub_count;
	bool captionsInit;
	HSPRITE m_hVoiceIcon;
	int voiceIconWidth;
	int voiceIconHeight;
};

class CHudJournal : public CHudBase
{
	struct JournalSection
	{
		const char* sectionName = nullptr;
		bool showInventory = false;
		bool alwaysShow = false;

		const char* headerMessage = nullptr;
		MessageStrings::ID messageId;
		const char* messageText = nullptr;
		std::vector<std::pair<int, int>> lineOffsets;

		const char* notificationMessage = nullptr;
		const char* notificationMessageRight = nullptr;
		const char* notificationSound = nullptr;
	};

	struct Notification
	{
		std::string message;
		float fadeTime;
		int alpha;
	};
public:
	int Init() override;
	void InitHUDData() override;
	int VidInit() override;
	int Draw(float flTime) override;
	void Update(float flTime, float flTimeDelta);

	void UserCmd_ShowJournal();
	void UserCmd_HideJournal();

	int MsgFunc_Journal( const char *pszName, int iSize, void *pbuf );
private:
	void InitJournal();
	void AddNotification(const char* message);

	std::vector<JournalSection> sections;
	std::vector<Notification> notifications;

	bool hasInventorySection;
public:
	bool m_iShowscoresHeld;
	bool HasInventorySection() const {
		return hasInventorySection;
	}
	bool ShouldDraw();
};

class CHudScoreboard : public CHudBase
{
public:
	int Init() override;
	void InitHUDData() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	int DrawPlayers( int xoffset, float listslot, int nameoffset = 0, const char *team = NULL ); // returns the ypos where it finishes drawing
	void UserCmd_ShowScores();
	void UserCmd_HideScores();
	int MsgFunc_ScoreInfo( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_TeamInfo( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_TeamScore( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_TeamScores( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_TeamNames( const char *pszName, int iSize, void *pbuf );
	void DeathMsg( int killer, int victim );
	void RebuildTeams();
	void UpdateTeams();
	int BestTeam();

	int m_iNumTeams;

	int m_iLastKilledBy;
	int m_fLastKillTime;
	int m_iPlayerNum;
	bool m_iShowscoresHeld;
};

//
//-----------------------------------------------------
//
class CHudStatusBar : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Reset() override;
	void ParseStatusString( int line_num );

	int MsgFunc_StatusText( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_StatusValue( const char *pszName, int iSize, void *pbuf );

protected:
	enum
	{ 
		MAX_STATUSTEXT_LENGTH = 128,
		MAX_STATUSBAR_VALUES = 8,
		MAX_STATUSBAR_LINES = 2
	};

	char m_szStatusText[MAX_STATUSBAR_LINES][MAX_STATUSTEXT_LENGTH];  // a text string describing how the status bar is to be drawn
	char m_szStatusBar[MAX_STATUSBAR_LINES][MAX_STATUSTEXT_LENGTH];	// the constructed bar that is drawn
	int m_iStatusValues[MAX_STATUSBAR_VALUES];  // an array of values for use in the status bar

	int m_bReparseString; // set to TRUE whenever the m_szStatusBar needs to be recalculated

	// an array of colors...one color for each line
	float *m_pflNameColors[MAX_STATUSBAR_LINES];

	cvar_t* hudcenter_id;
};

struct extra_player_info_t
{
	short frags;
	short deaths;
	short playerclass;
	short teamnumber;
	char teamname[MAX_TEAM_NAME];
};

struct team_info_t
{
	char name[MAX_TEAM_NAME];
	short frags;
	short deaths;
	short ping;
	short packetloss;
	bool ownteam;
	short players;
	bool already_drawn;
	bool scores_overriden;
	int teamnumber;
};

extern hud_player_info_t	g_PlayerInfoList[MAX_PLAYERS + 1];	   // player info from the engine
extern extra_player_info_t  g_PlayerExtraInfo[MAX_PLAYERS + 1];   // additional player info sent directly to the client dll
extern team_info_t			g_TeamInfo[MAX_TEAMS + 1];
extern int					g_IsSpectator[MAX_PLAYERS + 1];

//
//-----------------------------------------------------
//
class CHudDeathNotice : public CHudBase
{
public:
	int Init() override;
	void InitHUDData() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	int MsgFunc_DeathMsg( const char *pszName, int iSize, void *pbuf );

private:
	int m_HUD_d_skull;  // sprite index of skull icon
};

//
//-----------------------------------------------------
//
class CHudMenu : public CHudBase
{
public:
	int Init() override;
	void InitHUDData() override;
	int VidInit() override;
	void Reset() override;
	int Draw( float flTime ) override;
	int MsgFunc_ShowMenu( const char *pszName, int iSize, void *pbuf );

	void SelectMenuItem( int menu_item );

	int m_fMenuDisplayed;
	int m_bitsValidSlots;
	float m_flShutoffTime;
	int m_fWaitingForMore;
};

//
//-----------------------------------------------------
//
class CHudSayText : public CHudBase
{
public:
	int Init() override;
	void InitHUDData() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	int MsgFunc_SayText( const char *pszName, int iSize, void *pbuf );
	void SayTextPrint( const char *pszBuf, int iBufSize, int clientIndex = -1 );
	void EnsureTextFitsInOneLineAndWrapIfHaveTo( int line );
	friend class CHudSpectator;

private:
	struct cvar_s *	m_HUD_saytext;
	struct cvar_s *	m_HUD_saytext_time;
};

//
//-----------------------------------------------------
//
class CHudHealth : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float fTime ) override;
	void Reset() override;
	int MsgFunc_Health( const char *pszName,  int iSize, void *pbuf );
	int MsgFunc_Damage( const char *pszName,  int iSize, void *pbuf );
	int MsgFunc_Battery( const char *pszName,  int iSize, void *pbuf );
	int m_iHealth;
	int m_iMaxHealth;
	int m_HUD_dmg_bio;
	int m_HUD_cross;
	int m_HUD_divider;
	float m_fAttackFront, m_fAttackRear, m_fAttackLeft, m_fAttackRight;
	void GetHealthColor( int &r, int &g, int &b );
	void GetPainColor( int &r, int &g, int &b );
	float m_fFade;

	int m_HUD_suit_empty;
	int m_HUD_suit_full;

private:
	HSPRITE m_hSprite;
	HSPRITE m_hDamage;

	DAMAGE_IMAGE m_dmg[NUM_DMG_TYPES];
	int m_bitsDamage;

	int m_iBat;
	int m_iMaxBat;
	float m_fArmorFade;

	int DrawHealth(bool drawSeparator);
	void DrawArmor(int startX);
	int DrawPain( float fTime );
	int DrawDamage( float fTime );
	void CalcDamageDirection( Vector vecFrom );
	void UpdateTiles(float fTime, int bits );
};

//
//-----------------------------------------------------
//
class CHudFlashlight: public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Reset() override;
	int MsgFunc_Flashlight( const char *pszName,  int iSize, void *pbuf );
	int MsgFunc_FlashBat( const char *pszName,  int iSize, void *pbuf );
	int RightmostCoordinate();

	int bottomCoordinate;
private:
	HSPRITE m_hSprite1;
	HSPRITE m_hSprite2;
	HSPRITE m_hSprite3;
	HSPRITE m_hSprite4;
	HSPRITE m_hBeam;
	const wrect_t *m_prc1;
	const wrect_t *m_prc2;
	const wrect_t *m_prcBeam;
	const wrect_t *m_prc3;
	const wrect_t *m_prc4;
	float m_flBat;	
	int m_iBat;	
	int m_fOn;
	float m_fFade;
	int m_iWidth;		// width of the battery innards
};

class CHudNightvision : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Reset() override;
	int MsgFunc_Nightvision( const char *pszName, int iSize, void *pbuf );
	void DrawCSNVG(float flTime);
	void DrawOpforNVG(float flTime);
	dlight_t* MakeDynLight(float flTime, int r, int g, int b);
	void UpdateDynLight(dlight_t* dynLight, float radius, const Vector &origin);
	void RemoveCSdlight();
	void RemoveOFdlight();
	void UserCmd_NVGAdjustDown();
	void UserCmd_NVGAdjustUp();
	float CSNvgRadius();
	float OpforNvgRadius();
	float NvgFadeTime();
	bool IsOn() const;
private:
	bool m_fOn;
	dlight_t* m_pLightCS;
	dlight_t* m_pLightOF;
	HSPRITE m_hSprite;
	int m_iFrame, m_nFrameCount;
	float m_progress;
};
//
//-----------------------------------------------------
//
const int maxHUDMessages = 16;
struct message_parms_t
{
	client_textmessage_t	*pMessage;
	float	time;
	int x, y;
	int	totalWidth, totalHeight;
	int width;
	int lines;
	int lineLength;
	int length;
	int r, g, b;
	int text;
	int fadeBlend;
	float charTime;
	float fadeTime;
};

//
//-----------------------------------------------------
//

class CHudTextMessage : public CHudBase
{
public:
	int Init() override;
	static char *LocaliseTextString( const char *msg, char *dst_buffer, int buffer_size );
	static char *BufferedLocaliseTextString( const char *msg );
	const char *LookupString( const char *msg_name, int *msg_dest = NULL );
	int MsgFunc_TextMsg( const char *pszName, int iSize, void *pbuf );
	void LocalPrint(int msg_dest, const char* text);
};

//
//-----------------------------------------------------
//

class CHudMessage : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	int MsgFunc_HudText( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_GameTitle( const char *pszName, int iSize, void *pbuf );

	float FadeBlend( float fadein, float fadeout, float hold, float localTime );
	int XPosition( float x, int width, int lineWidth );
	int YPosition( float y, int height );

	void MessageAdd( const char *pName, float time, bool skipMissing = false );
	void MessageAdd(client_textmessage_t * newMessage );
	void MessageDrawScan( client_textmessage_t *pMessage, float time );
	void MessageScanStart();
	void MessageScanNextChar();
	void Reset() override;
	void SetColorParams( bool consoleFont );

private:
	client_textmessage_t		*m_pMessages[maxHUDMessages];
	float						m_startTime[maxHUDMessages];
	message_parms_t				m_parms;
	float						m_gameTitleTime;
	client_textmessage_t		*m_pGameTitle;

	int m_HUD_title_life;
	int m_HUD_title_half;

	int m_HUD_title_opposing;
	int m_HUD_title_force;
};

class CHudMonsterInfo : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw(float flTime) override;
	void Reset() override;
	int MsgFunc_MonsterInfo(const char *pszName, int iSize, void *pbuf);

private:
	cvar_t* m_pCvarShowMonsterInfo;

	char displayName[128];
	char healthDisplay[128];
	char armorDisplay[128];
	int health;
	int maxHealth;
	int armor;
	bool isMonster;
	bool isPlayer;
	bool isAlly;
	bool isMachine;
};

class CHudCombatText : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw(float flTime) override;
	void Reset() override;
	int MsgFunc_CombatText(const char *pszName, int iSize, void *pbuf);

private:
	struct CombatText
	{
		Vector pos;
		float startTime{0.0f};
		float damage{0.0f};
		int type{0};
	};

	cvar_t* hud_combattext;
	cvar_t* hud_combattext_time;
	cvar_t* hud_combattext_speed;

	size_t lastSlot;
	CombatText texts[8];
};

//
//-----------------------------------------------------
//

struct inventory_t
{
	std::string itemName;
	HSPRITE spr{0};
	wrect_t rc;
	unsigned char r{0}, g{0}, b{0}, a{0};
	int position{INVENTORY_PLACE_DEFAULT};
	int count{0};
	bool showInJournal{true};
	bool showCountWhenOne{false};

	bool CanRender() const {
		return !itemName.empty() && spr;
	}
	bool ShouldShowCount() const {
		return count > 1 || showCountWhenOne;
	}
};

struct tool_icon_t
{
	HSPRITE spr{0};
	wrect_t rc;
};

#define MAX_ICONSPRITES 6

class CHudStatusIcons : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	void Reset() override;
	void InitHUDData() override;
	int Draw( float flTime ) override;
	int MsgFunc_StatusIcon( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_Inventory( const char *pszName, int iSize, void *pbuf );
	int HandleCanisterItemMessage( const char *pszName, int iSize, void *pbuf, inventory_t& item );
	int MsgFunc_Antidotes( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_Radcans( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_Adrenalines( const char *pszName, int iSize, void *pbuf );

	void EnableIcon(const char *pszIconName, unsigned char red, unsigned char green, unsigned char blue, int number = 0, bool allowDuplicate = false);
	void DisableIcon(const char *pszIconName);
private:
	typedef struct
	{
		char szSpriteName[MAX_SPRITE_NAME_LENGTH];
		HSPRITE spr;
		wrect_t rc;
		unsigned char r, g, b;
		int number;
	} icon_sprite_t;

	icon_sprite_t m_IconList[MAX_ICONSPRITES];
public:
	inventory_t m_antidote;
	inventory_t m_radcan;
	inventory_t m_adrenaline;
	inventory_t m_InventoryList[MAX_INVENTORY_ITEMS];
	tool_icon_t m_tools[32];
};

//
//-----------------------------------------------------
//
class CHudMoveMode: public CHudBase
{
	enum
	{
		MovementStand,
		MovementRun,
		MovementCrouch,
		MovementJump,
	};
public:
	int Init() override;
	int VidInit() override;
	int Draw( float flTime ) override;
	void Reset() override;
	int MsgFunc_MoveMode( const char *pszName,  int iSize, void *pbuf );

	int bottomCoordinate;
private:
	HSPRITE m_hSpriteStand;
	HSPRITE m_hSpriteRun;
	HSPRITE m_hSpriteCrouch;
	HSPRITE m_hSpriteJump;
	const wrect_t *m_prcStand;
	const wrect_t *m_prcRun;
	const wrect_t *m_prcCrouch;
	const wrect_t *m_prcJump;
	short m_movementState;
};

class CHudMeter : public CHudBase
{
	uint16_t speed;
	short soundVolume;

	cvar_t* hud_speedometer;
	cvar_t* hud_speedometer_below_cross;
	cvar_t* hud_speedometer_height;
	cvar_t* hud_soundlevelmeter;

public:
	int Init() override;
	int VidInit() override;
	int Draw(float time) override;

	int MsgFunc_SoundVolume( const char *pszName,  int iSize, void *pbuf );

	void UpdateSpeed(const float velocity[2]);
};

struct MessageBoxData
{
	int messageBoxId;
	std::string message;
	std::vector<std::pair<int, int>> lineOffsets;
	float showTime;
	int scrollLines = 0;
};

class CHudMessageBox : public CHudBase
{
public:
	int Init() override;
	int VidInit() override;
	int Draw(float time) override;

	WindowGeometry GetWindowGeometry();
	int MsgFunc_MessageBox(const char *pszName,  int iSize, void *pbuf);

	bool HandleClientInput();
	bool HandleKeyDown(int keynum);
	bool HasActiveMessageBoxes();
	void ScrollUp();
	void ScrollDown();
	void PageUp();
	void PageDown();
private:
	std::vector<MessageBoxData> messageBoxes;
	int m_iMaxRowsPerWindow;
};

class CHudHint : public CHudBase
{
public:
	struct Hint
	{
		std::string key;
		std::string text;
		float startTime;
	};

	int Init() override;
	int VidInit() override;
	int Draw(float time) override;
	void Update(float flTime, float flTimeDelta);
	int MsgFunc_HudHint(const char *pszName, int iSize, void *pbuf);

private:
	void ParseKbAct();
	std::map<std::string, std::string> kbActMap;
	std::vector<Hint> hints;
	bool parsedKbAct;
};

struct FogProperties
{
	short r,g,b;

	float startDist;
	float endDist;
	float finalEndDist;
	float fadeDuration;
	bool affectSkybox;

	float density;
	short type;
};

#define CLIENT_FEATURE_VALUE_LENGTH 127

struct ConfigurableBooleanValue
{
	ConfigurableBooleanValue();
	bool enabled_by_default;
	bool configurable;
};

struct ConfigurableBoundedValue
{
	ConfigurableBoundedValue();
	ConfigurableBoundedValue(int defValue, int minimumValue, int maximumValue, bool config = true);
	int defaultValue;
	int minValue;
	int maxValue;
	bool configurable;
};

struct ConfigurableIntegerValue
{
	ConfigurableIntegerValue();
	int defaultValue;
	bool configurable;
};

struct ConfigurableFloatValue
{
	ConfigurableFloatValue();
	float defaultValue;
	bool configurable;
};

struct FlashlightFeatures
{
	FlashlightFeatures();

	ConfigurableBooleanValue custom;
	int color;
	int distance;
	ConfigurableBoundedValue fade_distance;
	ConfigurableBoundedValue radius;
};

struct NVGFeatures
{
	ConfigurableBoundedValue radius;
	int light_color;
	int layer_color;
	int layer_alpha;
};

#define MAX_WALLPUFF_COUNT 4

struct ClientFeatures
{
	ClientFeatures();

	enum class VerticalAlign : unsigned short
	{
		DEFAULT,
		MIDDLE,
		BOTTOM,
		TOP,
	};

	int hud_color;
	bool hud_color_configurable;
	ConfigurableBoundedValue hud_min_alpha;
	int hud_color_critical;

	ConfigurableFloatValue hud_scale;
	bool hud_draw_nosuit;
	int hud_color_nosuit;

	ConfigurableBooleanValue hud_armor_near_health;

	int hud_color_nvg;
	int hud_min_alpha_nvg;

	ConfigurableBooleanValue hud_tools_below_cross;

	FlashlightFeatures flashlight;

	ConfigurableBooleanValue view_bob;
	ConfigurableIntegerValue view_bob_style;
	ConfigurableBooleanValue viewmodel_lag;
	ConfigurableFloatValue rollangle;
	ConfigurableBooleanValue weapon_wallpuff;
	ConfigurableBooleanValue weapon_sparks;
	ConfigurableBooleanValue weapon_watersplash;
	ConfigurableBooleanValue gunsmoke;
	ConfigurableBooleanValue muzzlelight;

	ConfigurableBooleanValue crosshair_colorable;
	ConfigurableBooleanValue movemode;

	ConfigurableIntegerValue nvgstyle;

	NVGFeatures nvg_cs;
	NVGFeatures nvg_opfor;
	ConfigurableFloatValue nvg_fade_time;

	char nvg_empty_sprite[MAX_SPRITE_NAME_LENGTH];
	char nvg_full_sprite[MAX_SPRITE_NAME_LENGTH];

	char wall_puffs[MAX_WALLPUFF_COUNT][64];

	ConfigurableIntegerValue bloodsplatter_style;
	ConfigurableBooleanValue bloodstream;
	ConfigurableIntegerValue bloodstream_threshold;
	ConfigurableIntegerValue wallimpact_style;

	char bucket_slot_sprite[MAX_SPRITE_NAME_LENGTH];
	bool use_divider_sprite;
	bool weaponmode_uses_hud_color;

	VerticalAlign health_vertical_align;
	VerticalAlign armor_vertical_align;
	VerticalAlign weaponmode_vertical_align;

	fixed_string<64> water_hit_splash;
	fixed_string<64> water_hit_puff;
	fixed_string<64> water_hit_ripple;

	bool fullbright_textures;
};

#define MAX_DLIGHTS 32

struct DlightExtraData
{
	int key;
	int entindex;
};

class KeyedDLightManager
{
public:
	void Reset();
	void AddDlight(dlight_t* dl, int entindex = 0);
	void RemoveDlight(int key);
	void Update();
	void SetPosition(int key, const Vector& pos);
private:
	struct DlightAndData
	{
		dlight_t* dl = nullptr;
		int entindex = 0;
	};
	void Reset(DlightAndData& data);
	std::array<DlightAndData, 32> _dlights;
};

struct RectangleRenderProperties
{
	Color3 frameColor{255, 140, 0};
	Color3 backgroundColor{0, 0, 0};
	int frameAlpha = 255;
	int backgroundAlpha = 160;
	bool frameBlend = false;
	bool backgroundBlend = true;
};

//
//-----------------------------------------------------
//
class CHud
{
private:
	HUDLIST						*m_pHudList;
	HSPRITE						m_hsprLogo;
	int							m_iLogo;
	client_sprite_t				*m_pSpriteList;
	int							m_iSpriteCount;
	int							m_iSpriteCountAllRes;
	float						m_flMouseSensitivity;
	int							m_iConcussionEffect;

	int m_cachedMinAlpha; // cache per frame
	int m_cachedHudColor;
	int m_cachedTextColor;
	std::string m_playerModel;
	int m_forcedHudColor;
	int m_forcedHudColorNoSuit;
	int m_forcedHudColorCritical;
	byte m_forcedHudDrawNoSuit;

	// this is solely to track whether we need to reset the crosshair
	bool m_colorableCrosshair;
	int m_lastCrosshairColor;

public:
	HSPRITE						m_hsprCursor;
	float m_flTime;	   // the current client time
	float m_fOldTime;  // the time at which the HUD was last redrawn
	double m_flTimeDelta; // the difference between flTime and fOldTime
	Vector	m_vecOrigin;
	Vector	m_vecAngles;
	Vector	m_velocity;
	int		m_iKeyBits;
	int		m_iHideHUDDisplay;
	int		m_iFOV;
	int		m_Teamplay;
	int		m_iRes;
	int		m_iMaxRes;
	int		m_iHudNumbersYOffset;
	cvar_t  *m_pCvarDeveloper;
	cvar_t  *m_pCvarCheats;
	cvar_t  *m_pCvarZoomSensitivityRatio;
	cvar_t  *m_pCvarStealMouse;
	cvar_t	*m_pCvarDraw;
	cvar_t	*m_pCvarShowPos;
	cvar_t  *m_pAllowHD;
	cvar_t	*m_pCvarDrawMoveMode;
	cvar_t	*m_pCvarCrosshair;
	cvar_t	*m_pCvarCrosshairColorable;

	cvar_t	*m_pCvarMinAlpha;
	cvar_t	*m_pCvarHudRed;
	cvar_t	*m_pCvarHudGreen;
	cvar_t	*m_pCvarHudBlue;
	cvar_t	*m_pCvarArmorNearHealth;

	cvar_t	*m_pCvarObjectHint;

	cvar_t	*m_pCvarMOTDVGUI;
	cvar_t	*m_pCvarScoreboardVGUI;

	cvar_t	*m_pCvarHudToolsBelowCross;

	int m_iFontHeight;
	int DrawHudNumber( int x, int y, int iFlags, int iNumber, int r, int g, int b );
	int DrawHudNumber(int x, int y, int number, int r, int g, int b);
	std::pair<int, int> DrawHudNumberCentered(int x, int y, int number, int r, int g, int b);
	int DrawHudString( int x, int y, int iMaxX, const char *szString, int r, int g, int b, int length = -1 );
	int DrawHudStringReverse( int xpos, int ypos, int iMinX, const char *szString, int r, int g, int b );
	int DrawHudNumberString( int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b );
	int GetNumWidth( int iNumber, int iFlags );
	void DrawDarkRectangle( int x, int y, int wide, int tall );
	void DrawDarkRectangle( int x, int y, int wide, int tall, const RectangleRenderProperties& rectProps );

	struct ConsoleText
	{
		static int DrawString( int xpos, int ypos, int iMaxX, const char *szString, int r, int g, int b, int length = -1 );
		static int DrawString( int xpos, int ypos, const char *szString, int r, int g, int b, int length = -1 );
		static int DrawNumberString( int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b );
		static int DrawFloatNumberString( int xpos, int ypos, int iMinX, float number, int r, int g, int b );
		static int DrawStringReverse( int xpos, int ypos, int iMinX, const char *szString, int r, int g, int b, int length = -1 );
		static int LineWidth( const char *szString, int length = -1 );
		static int WidestCharacterWidth();
		static int LineHeight();
		static int DrawMultiLineString(const char* str, int xpos, int ypos, int xmax, const int LineHeight, int r, int g, int b);
		static std::vector<std::pair<int, int>> CalcLineOffsets(const char* str, int maxwidth);
	};

	struct AdditiveText
	{
		static int DrawString( int xpos, int ypos, int iMaxX, const char *szString, int r, int g, int b, int length = -1 );
		static int DrawString( int xpos, int ypos, const char *szString, int r, int g, int b, int length = -1 );
		static int DrawNumberString( int xpos, int ypos, int iMinX, int iNumber, int r, int g, int b );
		static int DrawStringReverse( int xpos, int ypos, int iMinX, const char *szString, int r, int g, int b, int length = -1 );
		static int LineWidth( const char *szString, int length = -1 );
		static int WidestCharacterWidth();
		static int LineHeight();
	};

	typedef ConsoleText UtfText;

	void HUDColorCmd();
	int HUDColor();
	int HUDColorCritical();
	int MinHUDAlpha() const;
	void RecacheValues();
	int GetCrosshairColor();
	void ResetCrosshair();
	int HUDTextColor();
	ClientFeatures clientFeatures;

	bool HasSuit() const
	{
		return (m_iItemBits & PLAYER_ITEM_SUIT) != 0;
	}
	bool DrawHUDNoSuit() const {
		if (m_forcedHudDrawNoSuit)
			return m_forcedHudDrawNoSuit == 1;
		return clientFeatures.hud_draw_nosuit;
	}
	bool HasFlashlight() const
	{
		return (m_iItemBits & PLAYER_ITEM_FLASHLIGHT) != 0;
	}
	bool HasNVG() const
	{
		return (m_iItemBits & PLAYER_ITEM_NIGHTVISION) != 0;
	}
	bool HasWeapon(int id) const
	{
		return (m_iWeaponBits & (1ULL << id)) != 0;
	}
	bool HasAnyWeapons() const
	{
		return m_iWeaponBits != 0;
	}
	bool ViewBobEnabled();
	int ViewBobStyle();
	bool ViewModelLagEnabled();
	int CalcMinHUDAlpha();
	bool DrawArmorNearHealth();
	bool DrawToolsBelowCross();
	bool WeaponWallpuffEnabled();
	bool WeaponSparksEnabled();
	bool WeaponWaterSplashEnabled();
	bool GunSmokeEnabled();
	bool MuzzleLightEnabled();
	bool CustomFlashlightEnabled();
	float FlashlightRadius();
	float FlashlightDistance();
	float FlashlightFadeDistance();
	color24 FlashlightColor();
	int NVGStyle();
	bool MoveModeEnabled();
	inline bool ShouldUseZoomedCrosshair() { return m_inScope; }
	bool CrosshairColorable();
	bool ShouldHideViewModel();
	bool InIronSight();
private:
	void ParseClientFeatures();
	static bool ClientFeatureEnabled(cvar_t *cVariable, bool defaultValue);

	// the memory for these arrays are allocated in the first call to CHud::VidInit(), when the hud.txt and associated sprites are loaded.
	// freed in ~CHud()
	HSPRITE *m_rghSprites;	/*[HUD_SPRITE_COUNT]*/			// the sprites loaded from hud.txt
	wrect_t *m_rgrcRects;	/*[HUD_SPRITE_COUNT]*/
	char *m_rgszSpriteNames; /*[HUD_SPRITE_COUNT][MAX_SPRITE_NAME_LENGTH]*/
public:
	HSPRITE GetSprite( int index ) 
	{
		return ( index < 0 ) ? 0 : m_rghSprites[index];
	}

	const wrect_t& GetSpriteRect( int index )
	{
		static wrect_t empty{0,0,0,0};
		return (index < 0) ? empty : m_rgrcRects[index];
	}

	const wrect_t* GetSpriteRectPointer( int index )
	{
		if (index < 0 || index >= m_iSpriteCount)
			return NULL;
		return &m_rgrcRects[index];
	}

	inline bool UsingHighResSprites()
	{
		// a1ba: only HL25 have higher resolution HUD spritesheets
		// and only accept HUD style changes if user has allowed HD sprites
		return m_iMaxRes > 640 && m_pAllowHD->value;
	}
	
	int GetSpriteIndex( const char *SpriteName );	// gets a sprite index, for use in the m_rghSprites[] array

	CHudAmmo		m_Ammo;
	CHudHealth		m_Health;
	CHudSpectator		m_Spectator;
	CHudGeiger		m_Geiger;
	CHudTrain		m_Train;
	CHudFlashlight	m_Flash;
	CHudMoveMode	m_MoveMode;
	CHudMessage		m_Message;
	CHudStatusBar   m_StatusBar;
	CHudDeathNotice m_DeathNotice;
	CHudSayText		m_SayText;
	CHudMenu		m_Menu;
	CHudAmmoSecondary	m_AmmoSecondary;
	CHudTextMessage m_TextMessage;
	CHudStatusIcons m_StatusIcons;
	CHudScoreboard	m_Scoreboard;
	CHudJournal	m_Journal;
	CHudMOTD	m_MOTD;
	CHudErrorCollection	m_ErrorCollection;
	CHudNightvision m_Nightvision;
	CHudCaption		m_Caption;
	CHudMonsterInfo		m_MonsterInfo;
	CHudMeter	m_Meter;
	CHudMessageBox	m_MessageBox;
	CHudCombatText	m_CombatText;
	CHudHint m_HudHint;

	void ParseModConfigs();
	bool IsDeveloperModeOn();
	bool CheatsOn();
	void Init();
	void VidInit();
	void Think();
	int Redraw( float flTime, int intermission );
	int UpdateClientData( client_data_t *cdata, float time );

	CHud() : m_pHudList(NULL), m_iSpriteCount(0) {}
	~CHud();			// destructor, frees allocated memory

	static HudSpriteRenderer& Renderer();

	// user messages
	int _cdecl MsgFunc_GameMode( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_Logo( const char *pszName,  int iSize, void *pbuf );
	int _cdecl MsgFunc_ResetHUD( const char *pszName,  int iSize, void *pbuf );
	void _cdecl MsgFunc_InitHUD( const char *pszName, int iSize, void *pbuf );
	void _cdecl MsgFunc_ViewMode( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_SetFOV( const char *pszName,  int iSize, void *pbuf );
	int  _cdecl MsgFunc_Concuss( const char *pszName, int iSize, void *pbuf );

	int _cdecl MsgFunc_Weapons( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_Items(const char* pszName, int iSize, void* pbuf);
	int _cdecl MsgFunc_SetFog( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_KeyedDLight( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_ObjectHint( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_PlTemplate( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_SoundScript( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_Capability( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_OnRope( const char *pszName, int iSize, void *pbuf );
	int _cdecl MsgFunc_Mirror( const char *pszName, int iSize, void *pbuf );

	// Screen information
	SCREENINFO	m_scrinfo;

	std::uint64_t m_iWeaponBits;
	int m_iItemBits;
	int m_suppressedCapabilities;
	bool m_fPlayerDead;
	bool m_onRope;
	bool m_inScope;
	int m_iIntermission;

	// sprite indexes
	int m_HUD_number_0;

	void AddHudElem( CHudBase *p );

	float GetSensitivity();

	void GetAllPlayersInfo();

	bool m_iHardwareMode;
	FogProperties fog;

	void LoadWallPuffSprites();
	int wallPuffCount;
	model_t* wallPuffs[MAX_WALLPUFF_COUNT];

	model_t* GetRandomWallPuff();

	bool m_bFlashlight;

	FollowerHud m_followersSpec;
	InventoryHudSpec m_inventorySpec;
	MessageStrings m_messageStrings;
	DisplayNames m_displayNames;
	JournalConfig m_journalConfig;
	ObjectHintManager objectHintManager;
	KeyedDLightManager keyedDlightManager;

	fixed_vector<FakeMirror, 32> fakeMirrors;
	bool HasActiveFakeMirrors() const;
	const char* PlayerModel() const {
		return m_playerModel.c_str();
	}

	HudSpriteRenderer hudRenderer;
	bool hasHudScaleInEngine;

	bool CanDrawStatusIcons();
	int TopRightInventoryCoordinate();
	bool UseVguiMOTD();
	bool UseVguiScoreBoard();

	bool HandleClientButton(int button);
	bool HandleKeyDown(int keynum);
	bool TopLevelWindowIsActive();
};

extern CHud gHUD;

extern int g_iPlayerClass;
extern int g_iTeamNumber;
extern int g_iUser1;
extern int g_iUser2;
extern int g_iUser3;
#endif
