#pragma once

#include <windows.h>
#include <ctime>
#include <string>

class CSessionTimer
{
public:
    CSessionTimer();
    ~CSessionTimer();

    // Create the child window (parent = main game window)
    BOOL Create(HWND hParent, HINSTANCE hInstance);
    BOOL Destroy();

    void Start();
    void Stop();

    int GetElapsedMinutes() const;
    std::string GetFormattedTime() const;

    HWND GetWindowHandle() const { return m_hWnd; }
    bool IsActive() const { return m_isActive; }

    // Reposition the timer relative to parent client area (e.g. top-right)
    void Reposition(HWND hParent);

private:
    static const TCHAR* m_lpszClassName;
    static CSessionTimer* m_pThis;

    HWND    m_hWnd;
    HWND    m_hParent;
    HINSTANCE m_hInstance;

    time_t  m_startTime;
    bool    m_isActive;

    // size (you can tweak)
    static const int kWidth = 200;
    static const int kHeight = 90;

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT OnWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnPaint(HWND hWnd);
    void OnTimer(HWND hWnd);
    void RefreshWindow(); // avoid name clash with ::UpdateWindow
};