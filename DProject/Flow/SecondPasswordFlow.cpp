//---------------------------------------------------------------------------
//
//
//---------------------------------------------------------------------------
#include "StdAfx.h"
#include "SecondPasswordFlow.h"
#include "../_Interface/04.SecondPassword/SecondPassword.h"
#include "../_Interface/Game/Fade.h"
#include "../ContentsSystem/ContentsSystem.h"
#include "../network/cCliAccount.h"
#include "FlowMgr.h"
#include "../DebugLog.h"

//---------------------------------------------------------------------------

namespace Flow
{
	CSecondPasswordFlow::CSecondPasswordFlow(int p_iID) : CFlow(p_iID), m_bBgmPlay(false), m_pSecondPassword(NULL),m_pFadeUI(NULL)
	{
		DEBUG_LOG("[SecondPasswordFlow] Constructor called, ID: %d", p_iID);
	}
	//---------------------------------------------------------------------------
	CSecondPasswordFlow::~CSecondPasswordFlow()
	{
	}
	//---------------------------------------------------------------------------
	BOOL CSecondPasswordFlow::Initialize()
	{
		DEBUG_LOG("[SecondPasswordFlow] Initialize START");

		if( g_pSoundMgr )
		{
			DEBUG_LOG("[SecondPasswordFlow] Playing music: Game_opening.mp3");
			g_pSoundMgr->PlayMusic( "Game_opening.mp3", 0.0f );
		}
		else
		{
			DEBUG_LOG("[SecondPasswordFlow] WARNING: g_pSoundMgr is NULL");
		}

		DEBUG_LOG("[SecondPasswordFlow] Creating cSecondPassword object");
		m_pSecondPassword = NiNew cSecondPassword;

		if( m_pSecondPassword )
		{
			DEBUG_LOG("[SecondPasswordFlow] cSecondPassword created successfully, calling Construct()");
			BOOL bConstructResult = m_pSecondPassword->Construct();
			DEBUG_LOG("[SecondPasswordFlow] Construct() returned: %d", bConstructResult);

			if( bConstructResult )
			{
				DEBUG_LOG("[SecondPasswordFlow] Construct() SUCCESS, calling Init()");
				m_pSecondPassword->Init();
				DEBUG_LOG("[SecondPasswordFlow] Init() completed");
			}
			else
			{
				DEBUG_LOG("[SecondPasswordFlow] ERROR: Construct() FAILED!");
			}
		}
		else
		{
			DEBUG_LOG("[SecondPasswordFlow] ERROR: Failed to create cSecondPassword object!");
		}

		DEBUG_LOG("[SecondPasswordFlow] Creating CFade object");
		m_pFadeUI = NiNew CFade;
		if( m_pFadeUI )
		{
			DEBUG_LOG("[SecondPasswordFlow] CFade created, calling Init()");
			m_pFadeUI->Init(CFade::FADE_IN, 0.5f);
		}
		else
		{
			DEBUG_LOG("[SecondPasswordFlow] WARNING: Failed to create CFade");
		}

		DEBUG_LOG("[SecondPasswordFlow] Setting Gaussian blur values");
		g_pEngine->SetGaussianBlurVal( 0.9f, 0.25f, 0.3f );

		DEBUG_LOG("[SecondPasswordFlow] Initialize COMPLETED");
		return TRUE;
	}

	void CSecondPasswordFlow::OnEnter(void)
	{
		DEBUG_LOG("[SecondPasswordFlow] OnEnter START");
		CFlow::OnEnter();

		// If secondary password is disabled, skip to server selection
		DEBUG_LOG("[SecondPasswordFlow] Checking if secondary password is disabled: %d", cCliAccount::s_bDisableSecondaryPassword);
		if (cCliAccount::s_bDisableSecondaryPassword)
		{
			DEBUG_LOG("[SecondPasswordFlow] Secondary password is DISABLED, skipping to server selection");
			// Skip secondary password and go directly to server selection
			FLOWMGR_ST.ChangeFlow(CFlow::FLW_SERVERSEL);
			return;
		}

		DEBUG_LOG("[SecondPasswordFlow] Secondary password is ENABLED, initializing contents");
		CONTENTSSYSTEM_PTR->InitializeContents(eContentsType::E_CT_SECOND_PASSWORD);
		DEBUG_LOG("[SecondPasswordFlow] OnEnter COMPLETED");
	}

	void CSecondPasswordFlow::OnExit(int p_iNextFlowID)
	{
		DEBUG_LOG("[SecondPasswordFlow] OnExit called, next flow ID: %d", p_iNextFlowID);
		CFlow::OnExit(p_iNextFlowID);
		CONTENTSSYSTEM_PTR->InitializeContents(eContentsType::E_CT_SECOND_PASSWORD);
		DEBUG_LOG("[SecondPasswordFlow] OnExit completed");
	}

	void CSecondPasswordFlow::ReservedChangeFlow(int p_iNextFlowID)
	{
		if( m_pFadeUI )
			m_pFadeUI->Reset(CFade::FADE_OUT, 0.5f);
	}
	//---------------------------------------------------------------------------
	void CSecondPasswordFlow::Terminate()
	{
		SAFE_NIDELETE(m_pFadeUI);
		SAFE_NIDELETE(m_pSecondPassword);
		RESOURCEMGR_ST.CleanUpResource();
	}

	BOOL CSecondPasswordFlow::OnMsgHandler(const MSG& p_kMsg)
	{
		CURSOR_ST.Input(p_kMsg);

		if( cMessageBox::UpdateList() )
			return FALSE;	

		if( m_pSecondPassword )
			m_pSecondPassword->UpdateKeyboard(p_kMsg);

		return FALSE;
	}

	void CSecondPasswordFlow::InputFrame()            // Input     
	{
		if( cMessageBox::UpdateList() )
			return;

		if( m_pSecondPassword )
			m_pSecondPassword->UpdateMouse();
	}
	//---------------------------------------------------------------------------
	bool CSecondPasswordFlow::LostDevice(void* p_pvData)
	{
		return true;
	}
	//---------------------------------------------------------------------------
	bool CSecondPasswordFlow::ResetDevice(bool p_bBeforeReset, void* p_pvData)
	{
		return true;
	}
	//---------------------------------------------------------------------------
	void CSecondPasswordFlow::RenderBackScreenFrame()
	{
		// 2D Screen
		if( m_pSecondPassword )
			m_pSecondPassword->RenderScreenUI();
	}
	//---------------------------------------------------------------------------
	void CSecondPasswordFlow::RenderSceneFrame()
	{
		// 3D 렌더, 월드, 캐릭터, 이팩트 등등 ...
		if( g_pEngine )
			g_pEngine->ResetRendererCamera();

		if( m_pSecondPassword )
			m_pSecondPassword->Render3DModel();

		if( g_pEngine )
			g_pEngine->Render();
	}
	//---------------------------------------------------------------------------
	void CSecondPasswordFlow::UpdateFrame()
	{
		CONTENTSSYSTEM_PTR->Update( (float)g_fDeltaTime );

		g_pSystemMsg->Update();

		if( m_pSecondPassword )
		{
			m_pSecondPassword->Update();
			m_pSecondPassword->Update3DAccumtime( g_fAccumTime );
		}

		if( m_pFadeUI )
			m_pFadeUI->Update(g_fDeltaTime);

		if( TOOLTIPMNG_STPTR )
			TOOLTIPMNG_STPTR->Update( g_fDeltaTime );

		CURSOR_ST.LoopReset();	//2016-02-23-nova
	}
	//---------------------------------------------------------------------------
	void CSecondPasswordFlow::RenderUIFrame()
	{
		if( g_pEngine )
			g_pEngine->ScreenSpace();

		if( m_pSecondPassword )
			m_pSecondPassword->Render();

		if( TOOLTIPMNG_STPTR )
			TOOLTIPMNG_STPTR->Render();

		if( g_pSystemMsg )
			g_pSystemMsg->Render();

		cMessageBox::RenderList();

		if( m_pFadeUI )
			m_pFadeUI->Render();
	}
}
//---------------------------------------------------------------------------