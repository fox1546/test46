// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include "SpiderSolitaire.h"

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

SpiderSolitaireGame g_game;
HBITMAP g_hbmBuffer = NULL;
HDC g_hdcBuffer = NULL;
int g_bufferWidth = 0;
int g_bufferHeight = 0;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

void CreateDoubleBuffer(HWND hWnd);
void DeleteDoubleBuffer();

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    DeleteDoubleBuffer();

    return (int) msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = NULL;
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance;

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, 1000, 700, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

void CreateDoubleBuffer(HWND hWnd)
{
    RECT rect;
    GetClientRect(hWnd, &rect);

    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    if (g_hbmBuffer != NULL && width == g_bufferWidth && height == g_bufferHeight)
    {
        return;
    }

    DeleteDoubleBuffer();

    HDC hdc = GetDC(hWnd);
    g_hdcBuffer = CreateCompatibleDC(hdc);
    g_hbmBuffer = CreateCompatibleBitmap(hdc, width, height);
    SelectObject(g_hdcBuffer, g_hbmBuffer);

    g_bufferWidth = width;
    g_bufferHeight = height;

    ReleaseDC(hWnd, hdc);
}

void DeleteDoubleBuffer()
{
    if (g_hbmBuffer != NULL)
    {
        DeleteObject(g_hbmBuffer);
        g_hbmBuffer = NULL;
    }
    if (g_hdcBuffer != NULL)
    {
        DeleteDC(g_hdcBuffer);
        g_hdcBuffer = NULL;
    }
    g_bufferWidth = 0;
    g_bufferHeight = 0;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        {
            RECT rect;
            GetClientRect(hWnd, &rect);
            CreateDoubleBuffer(hWnd);
        }
        break;

    case WM_SIZE:
        {
            CreateDoubleBuffer(hWnd);
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;

            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;

            case IDM_GAME_START:
            case IDM_GAME_NEW_DEAL:
                {
                    g_game.InitializeGame();
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                break;

            case IDM_GAME_CONFIG:
                {
                    int suitResult = MessageBox(hWnd, 
                        L"Select number of suits:\n\n"
                        L"   Yes    = 1 suit (Easy)\n"
                        L"   No     = 2 suits (Medium)\n"
                        L"   Cancel = 4 suits (Hard)",
                        L"Game Configuration - Suits", 
                        MB_YESNOCANCEL | MB_ICONQUESTION);
                    
                    if (suitResult != IDCANCEL) {
                        SuitCount newSuitCount;
                        if (suitResult == IDYES) {
                            newSuitCount = SUIT_1;
                        } else {
                            newSuitCount = SUIT_2;
                        }
                        
                        if (newSuitCount != g_game.GetSuitCount()) {
                            g_game.SetSuitCount(newSuitCount);
                            if (g_game.IsGameStarted()) {
                                int restartResult = MessageBox(hWnd,
                                    L"Suit count changed. Restart game with new settings?",
                                    L"Restart Game",
                                    MB_YESNO | MB_ICONQUESTION);
                                if (restartResult == IDYES) {
                                    g_game.InitializeGame();
                                }
                            }
                        }
                    } else {
                        if (g_game.GetSuitCount() != SUIT_4) {
                            g_game.SetSuitCount(SUIT_4);
                            if (g_game.IsGameStarted()) {
                                int restartResult = MessageBox(hWnd,
                                    L"Suit count changed to 4. Restart game with new settings?",
                                    L"Restart Game",
                                    MB_YESNO | MB_ICONQUESTION);
                                if (restartResult == IDYES) {
                                    g_game.InitializeGame();
                                }
                            }
                        }
                    }

                    CHOOSECOLOR cc;
                    static COLORREF acrCustClr[16];

                    ZeroMemory(&cc, sizeof(cc));
                    cc.lStructSize = sizeof(cc);
                    cc.hwndOwner = hWnd;
                    cc.lpCustColors = (LPDWORD)acrCustClr;
                    cc.rgbResult = g_game.GetBackgroundColor();
                    cc.Flags = CC_FULLOPEN | CC_RGBINIT;

                    if (ChooseColor(&cc) == TRUE)
                    {
                        g_game.SetBackgroundColor(cc.rgbResult);
                        InvalidateRect(hWnd, NULL, TRUE);
                    }
                }
                break;

            case IDM_GAME_HINT:
                {
                    MessageBox(hWnd, L"Hint feature coming soon", L"Hint", MB_OK | MB_ICONINFORMATION);
                }
                break;

            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            CreateDoubleBuffer(hWnd);

            RECT rect;
            GetClientRect(hWnd, &rect);
            HBRUSH hBrush = CreateSolidBrush(g_game.GetBackgroundColor());
            FillRect(g_hdcBuffer, &rect, hBrush);
            DeleteObject(hBrush);

            g_game.Draw(g_hdcBuffer, hWnd);

            BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top,
                   ps.rcPaint.right - ps.rcPaint.left,
                   ps.rcPaint.bottom - ps.rcPaint.top,
                   g_hdcBuffer, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);

            EndPaint(hWnd, &ps);
        }
        break;

    case WM_ERASEBKGND:
        {
            return (LRESULT)1;
        }
        break;

    case WM_LBUTTONDOWN:
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            g_game.OnLButtonDown(hWnd, x, y);
            InvalidateRect(hWnd, NULL, TRUE);
        }
        break;

    case WM_LBUTTONUP:
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            g_game.OnLButtonUp(hWnd, x, y);
        }
        break;

    case WM_MOUSEMOVE:
        {
            int x = LOWORD(lParam);
            int y = HIWORD(lParam);
            g_game.OnMouseMove(hWnd, x, y);
            if (wParam & MK_LBUTTON)
            {
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;

    case WM_SETCURSOR:
        {
            if (g_game.IsGameStarted() && (LOWORD(lParam) == HTCLIENT))
            {
                POINT pt;
                GetCursorPos(&pt);
                HWND hWndCursor = WindowFromPoint(pt);
                if (hWndCursor == hWnd)
                {
                    ScreenToClient(hWnd, &pt);
                    if (g_game.IsInStockPile(pt.x, pt.y) && !g_game.CanDealMore())
                    {
                        SetCursor(LoadCursor(NULL, IDC_NO));
                        return TRUE;
                    }
                }
            }
        }
        break;

    case WM_DESTROY:
        DeleteDoubleBuffer();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
