#pragma once 


#define		ACCOUNT_IP			"211.252.86.66"	// Change access IP for domestic game server transfer (KT Cloud)
 #ifdef VERSION_QA// Change access IP for domestic game server transfer (Naver Cloud)
 	#define		ACCOUNT_IP			"1.255.51.120"
 #else
 	#define		ACCOUNT_IP			"1.255.55.185"
 #endif
#ifdef VERSION_QA// Change access IP for domestic game server transfer (AWS)
#define		ACCOUNT_IP			"13.124.249.85"
#else
#define		ACCOUNT_IP			"76.223.32.7"
#endif

#define ACCOUNT_IP "177.44.75.179"
#define		ACCOUNT_PORT		7029

#include "_Lan_Korea.h"

#define	NAME_MIN_LEN				2
#define NAME_MAX_LEN				8
#define NAME_GUILD_MAX_LEN			14
#define NAME_FRIEND_COMMENT_LEN		23	//Ccreatename :: m_nmaxlengthbyte must also be modified in init
#define NAME_BLOCK_COMMENT_LEN		23	//Ccreatename :: m_nmaxlengthbyte must also be modified in init
#define NAME_GUILDRANK_COMMENT_LEN	21	//Ccreatename :: m_nmaxlengthbyte must also be modified in init
#define VERSION_FILE				"LauncherLib\\vDMO.ini"
#define SPLASH_LOGO

#define CHAT_LIMITE_SHOUTING_LV		20	// Shouting level limit

#define LANGAUGE_SELECT					// Language selection
#define GUILD_MARK_DOWN					// Guild mark download
#define USE_BARCODE_REDER				// Using barcode reader
#define USE_ID_SAVE						// Id Save
#define WEB_INFOMATION					// Use web information

#define USE_SHUTDOWN					// Shutdown system
//#define USE_SHUTDOWN_NOTICE_10		// Game announcement at 22:00

#define SYNC_DATA_LIST					// Sync data map processing and frame priority
#define SYNC_DATA_LIST_FRAME_1	1		// Sync data frame unit 1
#define SYNC_DATA_LIST_FRAME_2	1		// Sync data frame unit 2
#define	USE_CENTER_BAR					// Center bar

#define	ENABLE_KEYBOARD_CAMERA			// Keyboard camera rotation
#define	MATCHING_SYSTEM					// Matching system UI
#define	BATTLE_MATCH					// Get battle information

//	#define GUILD_INVITATION				// Guild invitation invite
//	#define STAND_ARRANGE_SERVER			// Fixed server arrangement

/************************************************************************/
/*								khc0729									*/
/************************************************************************/


#define SIMPLEFICATION						//2013.02.27(khc0729)	Simplification

//#define FIREWORK							//2013.05.01(khc0729)	Firecracker
//#define ADVENTURE_TAMER_CHANGE			//2013.05.07(khc0729)	Adventure-> Substability Sabers Replacement

/************************************************************************/
/*								 vf00									*/
/************************************************************************/

#define NEW_WAREHOUSESORT					//2012.08.03(vf00)	Warehouse compensation renewal
#ifdef NEW_WAREHOUSESORT
#define	WAREHOUSESORT						//2012.08.22(vf00)	Warehouse cleanup source protection
#endif
#define NEW_SHARESTASH						//2012.08.06(vf00)	Additional warehouse and new organization function

//#define TRICK_ORTREAT						//2012.10.15(vf00)	Add Halloween event

//#define SERVER_WAITING_LINE				//2013.01.15(vf00)	Add server queue

//#define CROSSWARS_SYSTEM					//2013.07.29(vf00)		디지몬 크로스워즈 시스템


//#define TUTORIAL_DISABLE					//2013.11.05(vf00)	Tutorial disabled
#define SIMPLE_TOOLTIP						//2013.11.13(vf00)	UI tooltip


/************************************************************************/
/*								lks007									*/
/************************************************************************/
#define CONSIGNMENT_SALE					//2012.09.25(lks007)	Find consignment store

//#define EXP_UNLIMITED						//2013.01.15(lks007)	If mission performance level and Digimon level differ by more than 15

#define DEBUFF_ITEM							//2013.08.07(lks007)	Debuff


#define CONSIGNMENT_BALLOON_CASH			//2013.12.11(lks007)	Consignment speech balloon with cash item type

#define LEVELUP_EFFECT_LOOP					//2014.01.23(lks007)	Experience bombs (?) Shows the level-up effect as much as the level increased.
#define SERVER_MONEY_SAVE_CHEAT				//2014.01.16(lks007)	Cheat key to store all users' money in the database


#define TAMER_IDLEANIMATION					//2014.03.25(lks007)	When tamer is idle, if you send and receive data with the server, need to stand up.




#define MEGAPHONE_BAN						//2014.05.28(lks007)	Speaker/Megaphone

#define EGG_PREFERMENT						//2014.07.09(lks007)	Exchange steel eggs with high level steel eggs (use of mystery machine)

//#define NECKLACE_ACCESSORY				//2014.08.13(lks007)	Necklace accessories (Set is searched by Define when checking the part processed by can A)


#define CONSIGNMENT_CREATE_RESTRICT			//2015.03.18(lks007)	So that consignment storage is not created near NPC and near portal.

/************************************************************************/
/*								chu8820									*/
/************************************************************************/
#define MINIGAME							//2013.02.20(chu8820)	Mini game

// #define UI_RENEWAL						//2013.05.16(chu8820)	UI renewal 05.16 ~ 10.15 (cancellation)
#define EMPLOYMENT_TAMERNAME				//2013.06.11(chu8820)	Tamer name output when opening consignment store

#define PC_BANG_SERVICE						//2013.08.29(chu8820)	PC room publication for Webzen
// #define PC_BANG_SERVICE_TEST				//2013.08.29(chu8820)	Webzen - Webzen test release mode

#define MASTERS_MATCHING					//2013.11.20(chu8820)	Masters matching ifdef pop (nmyteam); Can to release

#define CHEAT_ITEMRANK						//2013.11.21(chu8820)	Add rank items - cheat key
#define CHAT_BAN							//2013.12.04(chu8820)	Operation tool :: no chat
#define MONSTER_SKILL_GROWTH				//2013.12.18(chu8820)	Monster Skill :: Add growth

#define CHANGE_CHANNEL_LIMIT				//2013.12.31(chu8820)	Limited movement in case of saturated channel when moving channel
#define REPURCHASE							//2014.01.08(chu8820)	Store sales items Repurchase function

#define BUFFINFO_FIX						//2014.04.30(chu8820)	버프 정보(버프아이콘) UI 수정
#define GUILD_RENEWAL						//2014.06.25(chu8820)	길드 시스템 리뉴얼(길드스킬)

#define	KEYBOARD_MOVE						//2014.09.17(chu8820)	KEYBOARD MOVEMENT (DON RELATED)


#define DAMAGE_METER						//2014.11.05(chu8820)	Damage meter (combat statistics)


/************************************************************************/
/*							    kimhoshok                               */
/************************************************************************/
#define COSTUME_GENDER						//2014.02.11(kimhoshok)	Male, female - only costumes 2604, 2605
#define COSTUME_TAMER_ONLY					//2014.04.29(kimhoshok)	Costumes added for tamer

//#define TARGETUI_TIMEMASK_DELETE			//2014.05.07(kimhoshok)	Remove the time mask rendering of the target UI buff
//#define ZONEMAP_CLICK_MOVE				//2014.05.21(kimhoshok)	Move from Zone Map (M) to Ctrl + R Button - Update


#define MAKE_TACTICS_UI_UPGRADE				//2014.05.22(kimhoshok)	Digitama Hatching intermediate data UI modification use
#ifdef MAKE_TACTICS_UI_UPGRADE
#define TACTICS_USE_DATA_LV2				//(kimhoshok)			Use intermediate data
//#define TACTICS_USE_DATA_LV3
//#define TACTICS_USE_DATA_LV4
//#define TACTICS_USE_DATA_LV5
#endif

/************************************************************************/
/*								nova									*/
/************************************************************************/


/************************************************************************/
/*								nova									*/
/************************************************************************/

/********** 15.10.01 Fragmento ****************************************/	
//#define PARTY_BUFF_SHOW						// 2015.10.01(eiless84)	


/********** 15.11.26 ****************************************/
#define	MAP_REGION_SHOW							// 2015.11.26(eiless84) Local name on map, add hidden.






#define SDM_USER_UI_SKIN_CHANGE_20160331							// Easy to modify UI skins

#define SDM_CASHITEM_TRADE_LIMITED_20170214							// Cash item trade restriction function

//#define SDM_MASTERS_MATCHING_ICON_HIDE_20170220					// Masters matching icons hide the masters that match the Definy server, so that team information is provided.

#define SDM_TAMER_SERVERRELOCATE_20170911							// Tamer server movement function
#define SDM_TAMER_SERVERRELOCATE_NOCHECK_TAMERNAME_20170914			// Modifying the tamer name when moving the Tamer server

#define SDM_TAMERSLOT_EXPANSION_20170911							// Tamer slot extension function


//============================================================
//							leejiu
//============================================================
/********** 19.05.29 *****************************************/
#define LJW_TACTICS_SLOT_EXTEND_190529			// Mercenary slot expansion

//=============================================================================
//	Common Define dump modification (4 weeks after work is deleted without problems)
//=============================================================================
//#define CRASHDUMP_0305						//2014.03.05 Summary
//#define CRASHDUMP_0326						//2014.03.26 Summary
//#define CRASHDUMP_0424						//2014.04.24 Summary

// 16.06.07
#define LSJ_ALREADY_BUFF_CHECK						// 2016.06.07 Add syntax to check a duplicate buff effect. DM_TALK Table 30456 Number. // buff_check_msg requires the same function verification...



#define SDM_SECONDPASSWORD_REINFORCE_20180330		// Change the UI so that special characters can be entered in the second password entry window

#define MACROKEY_NOTINPUT							// The shortcut key input remains in the IME and prevents the key value. LKS007 13.06.11


#define SDM_DIGIMON_SHOW_SKILLEXP_TABLE_20190212	// Modify the Digimon Experience skill time to refer to the table in the table

#define LJW_TUTORIAL_RENEWAL_20191128				// Tutorial improvement

//========================================================================================
//
//  Distribution separation
//
//========================================================================================
//#define USECONSOLE

#ifdef _GIVE		// Distribution
//#define USE_DUMPER							//2014.02.18(kimhoshok)		Dumping dumps for Korea
#define DEFAULT_IME_HANGEUL						//2014.02.13(lks007)		When moving the map, the input language (IME) is changed to English

//#define	DEF_CORE_NPROTECT					// 2019.07.12				Game guard application
//#define	DEF_CORE_NO_GAMEGUARD

//#define SDM_RESOURCE_CHECKER_ENABLE			// Activation of resource modulation test function

//#define SDM_DEF_XIGNCODE3_20181107			// Domestic xigncode3 use

#ifdef VERSION_QA
//	#define DEF_CORE_NPROTECT_TEST	// 2015.06.08	Game guard application // active only when an alpha build
	#define	CHEAT_KEY
#endif

#elif NDEBUG		// Release

//#define USECONSOLE

//#define DEBUG_SYNC_CHAR					// Synchronization character for debugging
#define USE_DMO_INI							// Read initial configuration value in ini file

//#define ENABLE_KNOCKBACK					// Knockback available

//#define GM_CLOCKING						//2013.02.20 (CHU8820) Transparent item

//#define USE_DUMPER						// 2014.02.18 Korean Dump Dump Transfer Kimhoshok
//#define MOVIECAPTURE						// 2014.03.19 Live version Absolute use! F12 internal/no license/bandicam recording Kimhoshok
#define IGNORE_DISCONNECT_EXIT				// Check if the client will not be terminated, even if you receive a disconnect packet from the server.
//	#define ZONEMAP_CLICK_MOVE				// move from Zone Map (K: M) to Ctrl + R Button Kimhoshok - Undecided update


//#define	DEF_CORE_NPROTECT				// 2015.06.08 Game guard application
//#define DEF_CORE_NPROTECT_TEST			// 2015.06.08 Game guard application // active only when alpha build

#define SKIP_LOGO							// Skip logo

#else				// Debug
// 	#define MOVIECAPTURE					// 2014.03.19 Live version Absolute use! F12 internal/no license/bandicam recording Kimhoshok

#define DEBUG_SYNC_CHAR						// Sink character for Debug

#define USE_DMO_INI							// Read initial configuration value in ini file

#define CLIENT_MONSTER						// Monster table reports and others

#define ENABLE_KNOCKBACK					// Knockback

#define IGNORE_DISCONNECT_EXIT				// If you receive a disconnect packet from the server, the client does not terminate
#define ZONEMAP_CLICK_MOVE					// Move from Zone Map (M) to Ctrl + R button of Zone Map (M) 2014.05.21 Kimhoshok - Undecided
#define SKIP_LOGO							// Skip logo

#endif