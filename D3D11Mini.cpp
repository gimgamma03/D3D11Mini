// D3D11Mini.cpp : Win32 창 + D3D11 Clear/Present 루프

#include "framework.h"
#include "D3D11Mini.h"
#include "Gfx.h"
#include "Sprite.h"
#include "Tilemap.h"

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];
HWND g_hWnd = nullptr;

// Render bigger for screenshots; collision stays shorter so stacked platforms don't clip the head.
// Between row3 top(-0.2) and row5 bottom(0.0) clearance is 0.2 → halfY must stay < 0.1.
static constexpr float kPlayerRenderHalfX = 0.088f;
static constexpr float kPlayerRenderHalfY = 0.128f;
static PlayerState gPlayer = { -0.5f, -0.71f, 0.055f, 0.09f, 0.0f, 0.0f, true };

static void Update(float deltaTime)
{
    Tilemap_UpdatePlayer(gPlayer, deltaTime);
    Sprite_SetTransform(
        gPlayer.x,
        gPlayer.y,
        kPlayerRenderHalfX * 2.0f,
        kPlayerRenderHalfY * 2.0f);
}

static void Render()
{
    Gfx_Render(0.0f, 0.0f, 0.0f, 1.0f);
}

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR lpCmdLine,
                     _In_ int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_D3D11MINI, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_D3D11MINI));
    LARGE_INTEGER perfFreq = {};
    LARGE_INTEGER prevCounter = {};
    QueryPerformanceFrequency(&perfFreq);
    QueryPerformanceCounter(&prevCounter);

    MSG msg = {};
    while (msg.message != WM_QUIT)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        LARGE_INTEGER curCounter = {};
        QueryPerformanceCounter(&curCounter);
        const float deltaTime = static_cast<float>(
            static_cast<double>(curCounter.QuadPart - prevCounter.QuadPart) /
            static_cast<double>(perfFreq.QuadPart));
        prevCounter = curCounter;

        Update(deltaTime);
        Render();
    }

    Gfx_Shutdown();
    return static_cast<int>(msg.wParam);
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = {};

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_D3D11MINI));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_D3D11MINI);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    constexpr int kClientWidth = 1280;
    constexpr int kClientHeight = 720;

    RECT windowRect = { 0, 0, kClientWidth, kClientHeight };
    AdjustWindowRect(&windowRect, WS_OVERLAPPEDWINDOW, TRUE);

    const int windowWidth = windowRect.right - windowRect.left;
    const int windowHeight = windowRect.bottom - windowRect.top;

    g_hWnd = CreateWindowW(
        szWindowClass,
        szTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        0,
        windowWidth,
        windowHeight,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!g_hWnd)
    {
        return FALSE;
    }

    RECT clientRect = {};
    GetClientRect(g_hWnd, &clientRect);
    const int clientWidth = clientRect.right - clientRect.left;
    const int clientHeight = clientRect.bottom - clientRect.top;

    if (!Gfx_Init(g_hWnd, clientWidth, clientHeight))
    {
        MessageBoxW(g_hWnd, L"D3D11 초기화 실패", L"D3D11Mini", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);
    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            const int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_SIZE:
        {
            const int width = LOWORD(lParam);
            const int height = HIWORD(lParam);
            Gfx_Resize(width, height);
        }
        break;

    case WM_DESTROY:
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
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return TRUE;
        }
        break;
    }

    return FALSE;
}
