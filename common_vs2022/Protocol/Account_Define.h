#pragma once
#include "../pTamer.h"
#include "../pLimit.h"
#include "../cItemData.h"
#include "../pLogin.h"
#include "../pPass2.h"
#include "../ccertify.h"

struct sServerInfo
{
public:
	enum eSTATE{
		RUNNING = 0,	// 서버 가동중
		REPAIR,			// 서버 점검
		READY,			// 서버 준비
	};

	enum eCongestion
	{
		eComfortalbe,	// 쾌적
		eNormal,		// 보통
		eCrowded,		// 혼잡		
		eFull,			// 꽉참
	};

	sServerInfo():m_nIDX(0), m_nDisable(0), m_nClusterState(0), 
				  m_nTamerNumber(0),m_bNewServer(false),
				  m_nMaxTamerSlot(0),m_nOpenTamerSlot(0)
	{};

	~sServerInfo()
	{};

public:
	n4				m_nIDX;					// 서버 인덱스 번호
	u1				m_nDisable;				// 서버 사용 가능 여부, 0 : 가동중, 1: 점검중, 2: 대기중	eSTATE
	u1				m_nClusterState;		// 0 => 쾌적, 1 => 보통, 2 => 혼잡, 3 => 꽉참				eCongestion
	u1				m_nTamerNumber;			// 보유 캐릭서 갯수
	bool			m_bNewServer;			// 신서버 유무
	std::wstring	m_szClusterName;		// 서버 이름
	u1				m_nMaxTamerSlot;		// 최대 사용할수 있는 테이머 슬롯
	u1				m_nOpenTamerSlot;		// 사용하고 있는 테이머 슬롯
};

struct sSimpleCharacterInfo
{
	sSimpleCharacterInfo():m_nMapID(0), m_nTamerObjectTBIdx(0), m_nTamerLevel(1)
		,m_nDigimonObjectTBIdx(0),m_nDigimonLevel(1),m_nDigimonScale(0),m_nPat_Leader(0),m_nSlotNumber(-1)
		,m_nRelocateState( 0 )
	{};

	~sSimpleCharacterInfo()
	{};

public:
	n1				m_nSlotNumber;			// número do slot
	n2				m_nMapID;				// último número de mapa salvo
	n4				m_nTamerObjectTBIdx;	// Índice da tabela de objetos Tamer
	u1				m_nTamerLevel;			// nível mais doméstico
	u4				m_nDigimonObjectTBIdx;	// Índice da tabela de objetos Digimon 
	u1				m_nDigimonLevel;		// nível digimon
	n2				m_nDigimonScale;		// escala digimon
	u2				m_nPat_Leader;			// índice de gordura
	cItemData		m_TamerEquip[nLimit::Equip];	// Informações do equipamento Tamer
	std::wstring	m_szTamerName;			// nome domador
	std::wstring	m_szDigimonName;		// nome do digimon
	n4				m_nRelocateState;		// estado pré-domador
};


namespace nsLogin
{
	enum eLOGINSUBTYPE{
		NONE = 0,
		LOGIN = 1,					//계속 로그인 진행
		CHECK2NDPASS = 2 ,			//2차 비밀번호 인증
		SET2NDPASS = 3,				//2차 비밀번호 등록

		MAX = 255
	};
}
