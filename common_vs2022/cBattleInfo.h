#pragma once

namespace eBattleMatchScore
{
	enum
	{
		MatchWin = 0,
		MatchLose,
		MatchDraw,
		MatchTotal,
		eEnd,
	};
};

namespace eBattleMatchState
{
	enum
	{
		BattleVoid			= 0,	// Base state
		BattleNotMap,				// When there is no map
		BattleMatchReady,			// Request for match response
		BattleMatchStopResponse,	// Response finished
		BattleEnd,					// Complete shutdown
		BattleStart,				// First match start (only 1st round time is recorded)
		BattleMatchStart,			// Match start time
	};
};

namespace eBattleStats
{
	enum
	{
		Void		= 0,
		Wait		= 0,
		Start,
		OutCheck,	// Another team member has not entered, process results after 5 seconds of grace
		End,
		Out,
		Diconnect,
	};
};

namespace eBattleMatchListType
{
	enum
	{
		SingleBattle		= 0,	// Single battle (1 VS 1)
		DualSingleBattle,			// Duel
		ObserverMakeBattle,			// Observer for match
		ObserverFastBattle,			// Observer for immediate match start
		RandomTeamBattle,			// Random team battle (4 VS 4)
		PartyBattle,				// Party battle
		GuildBattle,				// Guild battle
		ManyBattle,					// Specific multiple battles
		eEnd,
	};
};

// 배틀 포인트에 따른 등급
namespace eBattleMatchGrade
{
	enum
	{
		Childhood			= 1,	// Childhood
		Growth,						// Growth
		Adulthood,					// Adulthood
		Whole,						// Whole
		Finality,					// Finality
		Extremity,					// Extremity
		Burst,						// Burst
		Unlimited,					// Unlimited
		eEnd,
	};
};

namespace eBattleMatchFail
{
	enum
	{
		LastRound,					// Last round has started
		NotFitUserCount,			// User count does not match
		Matching,					// Matching in progress
		LateResponse,				// Response was delayed
		NotInsMapMove,				// Cannot move to the map
		Waiting,					// Waiting
		Not_Available_Time,			// Participation is not possible at this time.

		Not_Table_Data,
		Battle_Availabe_Time = 2000, // Battle available time
		WaitingRegSucces = 3000		// Waiting registration success
	};
};

namespace eDualBattleFail
{
	enum
	{
		NotTamer = 0,				// No Tamer exists.
		NotUser,					// No user exists.
		NotMap,						// No map exists.
		InsMapMakeFail,				// Instance map creation failed.
		NotInsMap,					// Instance map does not exist.
		NotDual,					// Duel does not exist.

		BattleMatching,				// Matching in progress
		MoveMap,					// Moving to map
		NotParty,					// Opponent is not in a party
		SameParty,					// Same party
		RejectDual,					// Reject duel

		ObserverFail,				// Observer registration failed
		ObserverJoinFail,			// Observer match entry failed

		NPCTalk,					// NPC conversation failed
		Party,						// Party failed
		Battle,						// Battle failed
	};
};

// 듀얼배틀 응답 값
namespace eDualBattleRequest
{
	enum
	{
		battle_OK = 1,		// Accept
		NPCTalk_NO,			// Reject during NPC conversation
		Party_NO,			// Reject during party
		Battle_NO,			// Reject during battle
	};
};
namespace eBattleMatchEndStats
{
	enum
	{
		Shut_Down = 0,
		BattleTimeOver,				// Battle time over
		MatchTimeOver,				// Match time over
		BattleResult,				// Battle result
		BattleTamerOut,				// Tamer left during battle
		//BattleGiveUp,
	};
};



#ifdef NEW_BATTLE_SYSTEM
namespace eBattleMainMode
{
	enum
	{
		TEAM_BATTLE = 1,		// 팀 대전
	};
};

namespace eBattleSubMode
{
	enum
	{
		NONE		= 0		,		// 없음
		ONE_ON_ONE	= 1		,		// 1 vs 1
		TWO_ON_TWO			,		// 2 vs 2
		THREE_ON_THREE		,		// 3 vs 3
		FOUR_ON_FOUR		,		// 4 vs 4
		EIGHT_ON_EIGHT		,		// 8 vs 8
		SIXTEEN_ON_SIXTEEN	,		// 16 vs 16

		MAX_BATTLE_SUB_TYPE = SIXTEEN_ON_SIXTEEN,	// 배열 인덱스로 사용
	};
};

// 타입별 인원 최대수(팀별)
namespace eBattleTeamMemberMax
{
	enum
	{
		VS_1_MAX	= 1,
		VS_2_MAX	= 2,
		VS_3_MAX	= 3,
		VS_4_MAX	= 4,
		VS_8_MAX	= 8,
		VS_16_MAX	= 16,
	};
};

namespace eBattleEntry
{
	enum
	{
		NONE = 0,
		RANDOM,				// default는 random 참여
	};
};

namespace eBattleTeamType
{
	enum
	{
		NONE = 0,			// 소속된 팀 없음
		RED,
		BLUE,
	};
};

namespace eBattleMatchStats_new
{
	enum
	{
		NONE			= 0	,	// Base state
		AWAITING_RESPONSE	,	// Play response waiting
		END_RESPONSE		,	// Response complete
		BATTLE_PLAY			,	// Playing
		BATTLE_END			,	// Battle end
		TIME_OVER			,	// Time over

	};
};

namespace eBattleTamerStats
{
	enum
	{
//		NONE			= 0	,
		MATCH_WAITING		,	// Matching waiting
//		MATCH_COMPLETE		,	// Matching complete
//		BATTLE_PLAY_READY	,	// Battle play ready
//		BATTLE_PLAY			,	// Battle play
//		BATTLE_END			,	// Battle end
//		DIE					,	// Die
//		OUT					,
//		DISCONNECT			,
	};
};

namespace eBattleTimeOpen
{
	enum
	{
		OFF  = 0,
		ON
	};
};


namespace eErrorBattleMatch
{
	enum
	{
		BATTLE_ENTRY_REQUEST_SUCCESS	= 0	,	// Battle entry request success
		BATTLE_ALREADY_REQUEST				,	// Already requested participation
		BATTLE_PLAYING						,	// Battle playing
		BATTLE_READY_WAITING				,	// Battle ready waiting
		BATTLE_DIGIMON_LOW_LEVEL			,	// Participating Digimon level is low
		BATTLE_MAIN_MODE_NO_DATA			,	// Battle main mode data is missing
		BATTLE_SUB_MODE_NO_DATA				,	// Battle sub mode data is missing

		NOT_AVAILABLE_TIME					,	// Not available time

		NOT_TABLE_DATA						,
		BATTLE_AVAILABE_TIME		= 2000	,	// Battle available time
		WAITINGREGSUCCES			= 3000	,	// Waiting registration success
	};
};
#endif // NEW_BATTLE_SYSTEM


#define BATTLE_MAP_COUNT			1

#define TIME_RESPONSE				5	// Response time (seconds)
#define TIME_BATTLE_BEFORE			30	// Time before battle starts (seconds)
#define TIME_BATTLE_AFTER			10	// Time after battle (seconds)
#define TIME_MATCH_BEFORE			10	// Time given before the match (10 seconds) to use buffs
#define TIME_TAMER_OUT_CHECK		5	// If not entered within 5 seconds, the game ends

#define BATTLE_ENTRY_TAMER_MIN_LEVEL	30	// Minimum Tamer level to participate in battle
#define BATTLE_ENTRY_DIGIMON_MIN_LEVEL	1	// Minimum Digimon level to participate in battle


struct stCompensation
{
	// 0 : 승, 1 : 패, 2 : 무
	u4				nCoinCount[ eBattleMatchScore::MatchTotal ];
	u4				nBattlePoint[ eBattleMatchScore::MatchTotal ];
	n8				nBattleMoney[ eBattleMatchScore::MatchTotal ];
	u4				nBattleExp[ eBattleMatchScore::MatchTotal ];
	stCompensation()
	{
		/*ZeroMemory( nCoinCount, sizeof( nCoinCount ) );
		ZeroMemory( nBattlePoint, sizeof( nBattlePoint ) );
		ZeroMemory( nBattleMoney, sizeof( nBattleMoney ) );
		ZeroMemory( nBattleExp, sizeof( nBattleExp ) );*/
	}
};