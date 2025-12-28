
#pragma once 

#define _ONLY_KOR(x)       __T(x)			// Used only in the current Korean version
#define _ONLY_ENG(x)       __T(x)			// Used only in the current English version
#define _CUR_ENG(x)       __T(x)			// Already in English
#define _ERROR_MSG(x)       __T(x)			// Error message - Currently in Korean
#define _DEBUG_MSG(x)       __T(x)			// For debug message - displayed in English


#define FONT_WHITE		NiColor( 0.98f, 0.98f, 0.98f )
#define FONT_RED		NiColor( 0.98f, 0.1f, 0.1f )
#define FONT_GREEN		NiColor( 0, 0.98f, 0 )
#define FONT_YELLOW		NiColor( 0.98f, 0.98f, 0 )
#define FONT_GOLD		NiColor( 247/255.0f, 211/255.0f, 153/255.0f )
#define FONT_BLACK		NiColor( 0.02f, 0.02f, 0.02f )
#define FONT_GLAY		NiColor( 0.5f, 0.5f, 0.5f )
#define FONT_NEWGOLD	NiColor( 222/255.0f, 204/255.0f, 48/255.0f )
#define FONT_DARKBLUE	NiColor(0.5f, 0.8f, 1.0f)

#define DEFAULT_NAMECOLOR NiColor( 139.0f/255.0f, 248.0f/255.0f, 8.0f/255.0f )
#define PARTY_NAMECOLOR	NiColor( 28/255.0f, 102/255.0f, 193/255.0f )

#define BATTLE_SPEED_NORMAL				1.4f				// Flattening
#define BATTLE_SPEED_SKILL				1.4f				// skill
#define BATTLE_SPEED_RANGE				1.1f				// Projectile

#define DIMA_OAUTH_KEY_VALUE		"DiMaOAuthKey.value"

#ifdef VERSION_USA
	#include "common_vs2022/Define/Define_USA.h"
	#include "EngDefine.h"

#elif VERSION_TH
	#include "common_vs2022/Define/Define_TH.h"
	#include "ThaiDefine.h"

#elif VERSION_TW
	#include "common_vs2022/Define/Define_TW.h"
	#include "TaiwanDefine.h"

#elif VERSION_HK
	#include "common_vs2022/Define/Define_HK.h"
	#include "HongKongDefine.h"

#else
	#include "common_vs2022/Define/Define_KOR.h"
	#include "KorDefine.h"

#endif

#ifdef NEW_ATTAND_EVENT
	#define REWARD_SYSTEM_UI				//2017-03-08-New login access reward system
#endif

#ifdef ITEM_TIME_PASS_ACTIVE
	#define	ITEM_USE_TIME_PASS				//2017-04-04-New Time
#endif

#ifdef SERVER_KSW_DIGIMON_ARENA_RANK_20180312
	#define SDM_INFINITEWAR_RANKING_SYSTEM_20180312		// Digimon Arena Ranking System
#endif

#ifdef SERVER_KOREANDNS_VIPMEMBERMODE_181109
	#define SDM_VIP_SYSTEM_20181105						// Add VIP content system
#endif

#ifdef SERVER_KSW_DIGIMONBOOK_EXTEND_181116
	#define SDM_DIGIMONBOOK_EXTEND_20181126				//Increase in the number of subsystems in Digimon Encyclopedia
#endif

#ifdef SERVER_KSW_SKILL_LV_EXPEND_181205
	#define SDM_DIGIMONSKILL_LV_EXPEND_20181206		// Digimon skill level expansion
#endif

#ifdef SERVER_KSW_MACRO_RENEW_181214
	#define SDM_MACRO_PROTECT_RENEW_20181217		// Macro protector renewal
	#ifdef SERVER_KSW_MACRO_QUESTION_190517
		#define SDM_MACRO_PROTECT_QUESTION_20190524
	#endif
#endif

#ifdef SERVER_KSW_XEVOLUTION_1_180615
	#define SDM_TAMER_XGUAGE_20180628					// Set X antibody gauge and item use
#endif

#ifdef SERVER_KSW_ADD_BRACELET_181106
	#define SDM_TAMER_EQUIP_ADD_BRACELET_20181031			// Tamer - When adding a new equipment bracelet, it must be added to the 8 defined days of the Cs GBChar library.
#endif

#ifdef SERVER_KOREANDNS_DIGIMON_TRANSCENDENCE_190412
	#define SDM_DIGIMON_TRANSCENDENCE_CONTENTS_20190507	// Update related to Digimon transcendence
#endif

#ifdef SERVER_KOREANDNS_UIRENEWAL_ITEMSCANMODE_190318
	#define UI_ITEMSCAN_RENEWAL					// Improvements in item verification
#endif
#if defined (SERVER_KOREANDNS_UIRENEWAL_INVENTORYMODE_190325) && defined (SERVER_KOREANDNS_UIRENEWAL_ITEMSORTMODE_190226)
	#define UI_INVENTORY_RENEWAL				// Inventory improvements
	#define WAREHOUSE_SERVER_SORT				// Organize your warehouse on the server
#endif

#ifdef SERVER_KOREANDNS_LINKEDACCESSORY_190822
	#define LJW_ENCHANT_OPTION_DIGIVICE_190904		// Add Digivice enchantment option - Cs GBChar - must be added to set
#endif

#ifdef SERVER_KSW_ITEM_TIME_CHARGE_190716
	#define LJW_EQUIPSYSTEM_190724					// Equipment, property synthesizer integration + equipment charging system added
#endif

//All countries apply
#define SDM_CHET_ULIST_LOG_FILE_SAVE_20190110		// Added to be saved as a log file when the ulist cheat key is used

#ifdef SERVER_KSW_DAILYCHECKEVENT_191014
	#define LJW_DAILYCHECKEVENT_191030				// Daily Book Event
#endif

#define TOOLTIP_SKILL_ADD_BASEATT				// Skill damage improvement - skill + normal attack power = applied to all countries

#ifdef SERVER_KSW_DIGIMON_EFFECT_CHANGE_191230
	#define SDM_DIGIMON_PARTSSYSTEM_20200115	// Digimon skin swap item added
#endif

#ifdef _DEBUG
#define USECONSOLE 1
#endif

#include "_LanConvert.h"
