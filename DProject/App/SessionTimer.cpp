#include "SessionTimer.h"
#include <cstdio>
#include "stdafx.h"

const TCHAR* CSessionTimer::m_lpszClassName = TEXT("SessionTimerClass");
CSessionTimer* CSessionTimer::m_pThis = NULL;

CSessionTimer::CSessionTimer()
    : m_hWnd(NULL)
    , m_hParent(NULL)
    , m_hInstance(NULL)
    , m_startTime(0)
    , m_isActive(false)
{
}

CSessionTimer::~CSessionTimer()
{
    Destroy();
}

LRESULT CALLBACK CSessionTimer::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_CREATE)
    {
        CSessionTimer* pThis = (CSessionTimer*)((CREATESTRUCT*)lParam)->lpCreateParams;
        m_pThis = pThis;
    }

    if (m_pThis)
        return m_pThis->OnWindowProc(hWnd, uMsg, wParam, lParam);

    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT CSessionTimer::OnWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        // set a 1-second timer id=1
        ::SetTimer(hWnd, 1, 1000, NULL);
        break;

    case WM_PAINT:
        OnPaint(hWnd);
        break;

    case WM_TIMER:
        OnTimer(hWnd);
        break;

    case WM_DESTROY:
        ::KillTimer(hWnd, 1);
        m_pThis = NULL;
        break;

    default:
        return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }

    return 0;
}

BOOL CSessionTimer::Create(HWND hParent, HINSTANCE hInstance)
{
    m_hParent = hParent;
    m_hInstance = hInstance;

    // register class (safe to skip if already registered)
    WNDCLASSEX wcex = { 0 };
    wcex.cbSize = sizeof(wcex);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = NULL;
    wcex.hCursor = ::LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = CreateSolidBrush(RGB(30, 30, 35));
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = m_lpszClassName;
    wcex.hIconSm = NULL;

    if (!RegisterClassEx(&wcex) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return FALSE;

    // create child window (initial pos; we'll reposition right after)
    m_hWnd = CreateWindowEx(
        0,
        m_lpszClassName,
        TEXT(""),
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        0, 0,
        kWidth, kHeight,
        hParent,
        NULL,
        hInstance,
        (LPVOID)this
    );

    if (!m_hWnd)
        return FALSE;

    // position it correctly immediately
    Reposition(hParent);

    return TRUE;
}

BOOL CSessionTimer::Destroy()
{
    if (m_hWnd)
    {
        ::DestroyWindow(m_hWnd);
        m_hWnd = NULL;
    }
    return TRUE;
}

void CSessionTimer::Start()
{
    m_startTime = time(NULL);
    m_isActive = true;
    RefreshWindow();
}

void CSessionTimer::Stop()
{
    m_isActive = false;
    RefreshWindow();
}

int CSessionTimer::GetElapsedMinutes() const
{
    if (!m_isActive) return 0;
    time_t now = time(NULL);
    int elapsed = static_cast<int>(difftime(now, m_startTime));
    return elapsed / 60;
}

std::string CSessionTimer::GetFormattedTime() const
{
    if (!m_isActive) return "00:00";
    time_t now = time(NULL);
    int elapsed = static_cast<int>(difftime(now, m_startTime));
    int minutes = elapsed / 60;
    int seconds = elapsed % 60;
    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d", minutes, seconds);
    return std::string(buf);
}

void CSessionTimer::OnPaint(HWND hWnd)
{
    PAINTSTRUCT ps;
    HDC hDC = BeginPaint(hWnd, &ps);

    RECT rect;
    ::GetClientRect(hWnd, &rect);

    // background
    HBRUSH hBk = CreateSolidBrush(RGB(30, 30, 35));
    FillRect(hDC, &rect, hBk);
    DeleteObject(hBk);

    // title
    SetTextColor(hDC, RGB(100, 200, 255));
    SetBkMode(hDC, TRANSPARENT);

    HFONT hTitleFont = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hOld = (HFONT)SelectObject(hDC, hTitleFont);

    RECT titleR = { 8, 6, rect.right - 8, 26 };
    DrawTextW(hDC, L"Session Time", -1, &titleR, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hDC, hOld);
    DeleteObject(hTitleFont);

    // time string
    std::string timeStr = GetFormattedTime();

    HFONT hTimeFont = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Courier New");
    hOld = (HFONT)SelectObject(hDC, hTimeFont);
    SetTextColor(hDC, RGB(50, 180, 255));

    RECT timeR = { 8, 30, rect.right - 8, 60 };
    DrawTextA(hDC, timeStr.c_str(), -1, &timeR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hDC, hOld);
    DeleteObject(hTimeFont);

    // minutes text
    char minuteBuf[64];
    snprintf(minuteBuf, sizeof(minuteBuf), "(%d minutes)", GetElapsedMinutes());
    SetTextColor(hDC, RGB(150, 150, 150));
    RECT minR = { 8, 60, rect.right - 8, rect.bottom - 6 };
    DrawTextA(hDC, minuteBuf, -1, &minR, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    EndPaint(hWnd, &ps);
}

void CSessionTimer::OnTimer(HWND hWnd)
{
    if (m_isActive)
    {
        ::InvalidateRect(hWnd, NULL, FALSE);
        ::UpdateWindow(hWnd);
    }
}

void CSessionTimer::RefreshWindow()
{
    if (m_hWnd)
    {
        ::InvalidateRect(m_hWnd, NULL, FALSE);
        ::UpdateWindow(m_hWnd);
    }
}

void CSessionTimer::SetChannelInfo(int channelX, int channelY, int channelWidth, int channelHeight)
{
    m_channelX = channelX;
    m_channelY = channelY;
    m_channelWidth = channelWidth;
    m_channelHeight = channelHeight;
}

void CSessionTimer::Reposition(HWND hParent)
{
    if (!hParent || !m_hWnd) return;

    RECT rcClient;
    ::GetClientRect(hParent, &rcClient);

    // Channel'ın solunda konumlandır
    // Channel sağ üst köşede (714, 2) konumunda olduğu için
    const int marginBetween = 5;  // Channel ile SessionTimer arasında boşluk

    int newX = m_channelX - kWidth - marginBetween;  // Channel'ın soluna yerleştir
    int newY = m_channelY;  // Channel ile aynı Y koordinatında

    // Ekran sınırlarını kontrol et
    if (newX < 0) newX = 0;
    if (newY < 0) newY = 0;

    ::SetWindowPos(m_hWnd, HWND_TOP, newX, newY, kWidth, kHeight, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}