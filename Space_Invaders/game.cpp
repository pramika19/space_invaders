#include "Game.h"
#include "resource.h"
#include <commdlg.h>
#include <stdexcept>
#include <algorithm>
#include <sstream>
#pragma comment(lib, "msimg32.lib")

std::wstring const Game::s_class_name = L"Game";
std::wstring const Game::s_child_class_name = L"ChildClass";

struct SpriteData {
    HBITMAP sprite;
    int frameIndex;
    int frameWidth;
    int frameHeight;
    int totalFrames;
};

LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    SpriteData* spriteData = reinterpret_cast<SpriteData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (message)
    {
    case WM_NCCREATE:
    {
        LPCREATESTRUCTW pcs = reinterpret_cast<LPCREATESTRUCTW>(lParam);
        SpriteData* data = reinterpret_cast<SpriteData*>(pcs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(data));
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (spriteData && spriteData->sprite)
        {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, spriteData->sprite);
            int srcX = spriteData->frameIndex * spriteData->frameWidth;
            TransparentBlt(hdc,
                0, 0,
                spriteData->frameWidth, spriteData->frameHeight,
                memDC,
                srcX, 0,
                spriteData->frameWidth, spriteData->frameHeight,
                RGB(255, 0, 255)); 
            SelectObject(memDC, oldBmp);
            DeleteDC(memDC);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

LRESULT CALLBACK BulletWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_NCCREATE:
    {
        LPCREATESTRUCTW pcs = reinterpret_cast<LPCREATESTRUCTW>(lParam);
        COLORREF bulletColor = (COLORREF)pcs->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)bulletColor);
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        COLORREF bulletColor = (COLORREF)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        HBRUSH hbr = CreateSolidBrush(bulletColor);
        FillRect(hdc, &ps.rcPaint, hbr);
        DeleteObject(hbr);
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

bool Game::register_class()
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = window_proc_static;
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = s_class_name.c_str();
    return RegisterClassExW(&wc) != 0;
}

bool Game::register_child_class()
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = ChildWndProc;
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = s_child_class_name.c_str();
    return RegisterClassExW(&wc) != 0;
}

bool Game::register_bullet_class()
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = BulletWndProc;
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BulletClass";
    return RegisterClassExW(&wc) != 0;
}

HWND Game::create_window()
{
    return CreateWindowExW(0,
        s_class_name.c_str(),
        L"Space Invaders",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
        CW_USEDEFAULT, 0,
        CW_USEDEFAULT, 0,
        nullptr, nullptr,
        m_instance, this);
}

LRESULT CALLBACK Game::window_proc_static(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    Game* app = nullptr;
    if (message == WM_NCCREATE)
    {
        LPCREATESTRUCTW pcs = reinterpret_cast<LPCREATESTRUCTW>(lparam);
        app = static_cast<Game*>(pcs->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    else
    {
        app = reinterpret_cast<Game*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    }
    if (app)
        return app->window_proc(window, message, wparam, lparam);
    return DefWindowProcW(window, message, wparam, lparam);
}
INT_PTR CALLBACK GameOverDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_INITDIALOG:
    {
        int finalScore = *(reinterpret_cast<int*>(lParam));
        wchar_t scoreText[50];
        wsprintfW(scoreText, L"Final Score: %d", finalScore);
        SetDlgItemTextW(hDlg, ID_SCORE, scoreText);
    }
    return TRUE;
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        break;
    }
    return FALSE;
}


void Game::reset_game()
{
    for (auto& b : m_bullets)
    {
        if (b.active)
            DestroyWindow(b.hwnd);
    }
    m_bullets.clear();

    for (auto& enemy : m_enemies)
    {
        if (enemy.active)
            DestroyWindow(enemy.hwnd);
    }
    m_enemies.clear();

    m_score = 0;

    RECT rc;
    GetClientRect(m_main, &rc);
    int clientWidth = rc.right - rc.left;
    int clientHeight = rc.bottom - rc.top;
    m_playerX = (clientWidth - m_shipFrameWidth) / 2;
    m_playerY = clientHeight - m_shipFrameHeight - 10;
    MoveWindow(m_player, m_playerX, m_playerY, m_shipFrameWidth, m_shipFrameHeight, TRUE);

    int startX = 50;
    int startY = 50;
    int spacingX = 60;
    int spacingY = 60;
    for (int row = 0; row < 2; ++row)
    {
        for (int col = 0; col < 11; ++col)
        {
            Enemy e;
            e.x = startX + col * spacingX;
            e.y = startY + row * spacingY;
            e.active = true;
            SpriteData* enemySpriteData = new SpriteData;
            enemySpriteData->sprite = m_invaderSprite; 
            enemySpriteData->frameIndex = 0;
            enemySpriteData->frameWidth = m_invaderFrameWidth;
            enemySpriteData->frameHeight = m_invaderFrameHeight;
            enemySpriteData->totalFrames = m_invaderTotalFrames;

            e.hwnd = CreateWindowExW(0,
                s_child_class_name.c_str(),
                L"",
                WS_CHILD | WS_VISIBLE,
                e.x, e.y,
                m_invaderFrameWidth, m_invaderFrameHeight,
                m_main,
                nullptr,
                m_instance,
                enemySpriteData);
            m_enemies.push_back(e);
        }
    }
    InvalidateRect(m_main, nullptr, TRUE);
}

void Game::UpdateBackgroundMenu()
{
    HMENU hMenu = GetMenu(m_main);
    CheckMenuItem(hMenu, ID_BACKGROUND_SOLID, MF_BYCOMMAND | ((m_bgMode == 0) ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_BACKGROUND_FILL, MF_BYCOMMAND | ((m_bgMode == 1) ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_BACKGROUND_CENTER, MF_BYCOMMAND | ((m_bgMode == 2) ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_BACKGROUND_TILE, MF_BYCOMMAND | ((m_bgMode == 3) ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hMenu, ID_BACKGROUND_FI, MF_BYCOMMAND | ((m_bgMode == 4) ? MF_CHECKED : MF_UNCHECKED));
}


LRESULT Game::window_proc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;

    case WM_DESTROY:
        if (window == m_main)
            PostQuitMessage(EXIT_SUCCESS);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
            SetLayeredWindowAttributes(window, 0, (BYTE)((255 * 40) / 100), LWA_ALPHA);
        else
            SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
        return 0;
    case WM_MOUSEMOVE:
    {
        SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE | TME_NONCLIENT;
        tme.hwndTrack = window;
        TrackMouseEvent(&tme);
        break;
    }
    case WM_MOUSELEAVE:
        SetLayeredWindowAttributes(window, 0, (BYTE)((255 * 40) / 100), LWA_ALPHA);
        break;

    case WM_KEYDOWN:
    {
        switch (wParam)
        {
        case VK_LEFT:
        {
            m_playerX -= 10;
            if (m_playerX < 0)
                m_playerX = 0;
            MoveWindow(m_player, m_playerX, m_playerY, m_shipFrameWidth, m_shipFrameHeight, TRUE);
            break;
        }
        case VK_RIGHT:
        {
            RECT rc;
            GetClientRect(m_main, &rc);
            int maxX = rc.right - m_shipFrameWidth;
            m_playerX += 10;
            if (m_playerX > maxX)
                m_playerX = maxX;
            MoveWindow(m_player, m_playerX, m_playerY, m_shipFrameWidth, m_shipFrameHeight, TRUE);
            break;
        }
        case VK_SPACE:
        {
            Bullet b;
            b.x = m_playerX + (m_shipFrameWidth / 2) - 2;
            b.y = m_playerY - 15;
            b.active = true;
            b.hwnd = CreateWindowExW(0,
                L"BulletClass",   
                L"",
                WS_CHILD | WS_VISIBLE,
                b.x, b.y,
                5, 15,
                m_main,
                nullptr,
                m_instance,
                (LPVOID)RGB(0, 0, 0));  
            m_bullets.push_back(b);
            break;
        }
        }
    }
    break;

    case WM_COMMAND:
    {
        switch (LOWORD(wParam))
        {
        case ID_GAME_NEWGAME:
            reset_game();
            break;

        case ID_GAMESIZE_SMALL:
        {
            SetWindowPos(m_main, nullptr, 0, 0, 640, 480, SWP_NOMOVE | SWP_NOZORDER);
            HMENU hMenu = GetMenu(m_main);
            CheckMenuItem(hMenu, ID_GAMESIZE_SMALL, MF_BYCOMMAND | MF_CHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_MEDIUM, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_LARGE, MF_BYCOMMAND | MF_UNCHECKED);
            DrawMenuBar(m_main);
            break;
        }
        case ID_GAMESIZE_MEDIUM:
        {
            SetWindowPos(m_main, nullptr, 0, 0, 800, 600, SWP_NOMOVE | SWP_NOZORDER);
            HMENU hMenu = GetMenu(m_main);
            CheckMenuItem(hMenu, ID_GAMESIZE_SMALL, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_MEDIUM, MF_BYCOMMAND | MF_CHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_LARGE, MF_BYCOMMAND | MF_UNCHECKED);
            DrawMenuBar(m_main);
            break;
        }
        case ID_GAMESIZE_LARGE:
        {
            SetWindowPos(m_main, nullptr, 0, 0, 1024, 768, SWP_NOMOVE | SWP_NOZORDER);
            HMENU hMenu = GetMenu(m_main);
            CheckMenuItem(hMenu, ID_GAMESIZE_SMALL, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_MEDIUM, MF_BYCOMMAND | MF_UNCHECKED);
            CheckMenuItem(hMenu, ID_GAMESIZE_LARGE, MF_BYCOMMAND | MF_CHECKED);
            DrawMenuBar(m_main);
            break;
        }


        case ID_BACKGROUND_SOLID:
        {
            CHOOSECOLOR cc = { 0 };
            static COLORREF acrCustClr[16] = { 0 };
            cc.lStructSize = sizeof(cc);
            cc.hwndOwner = m_main;
            cc.lpCustColors = acrCustClr;
            cc.Flags = CC_FULLOPEN | CC_RGBINIT;
            cc.rgbResult = m_bgColor;
            if (ChooseColorW(&cc))
            {
                m_bgColor = cc.rgbResult;
                m_bgMode = 0;
                UpdateBackgroundMenu();
                InvalidateRect(m_main, nullptr, TRUE);
            }
            break;
        }
        case ID_BACKGROUND_IM:
        {
            OPENFILENAME ofn = { 0 };
            wchar_t szFile[260] = { 0 };
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = m_main;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = (DWORD)std::size(szFile);
            ofn.lpstrFilter = L"Bitmap Files (*.bmp)\0*.bmp\0All Files (*.*)\0*.*\0";
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
            if (GetOpenFileNameW(&ofn))
            {
                if (m_bgImage)
                {
                    DeleteObject(m_bgImage);
                    m_bgImage = nullptr;
                }
                m_bgImage = (HBITMAP)LoadImageW(m_instance, szFile, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
                if (!m_bgImage)
                {
                    MessageBoxW(m_main, L"Failed to load image", L"Error", MB_OK | MB_ICONERROR);
                }
                m_bgMode = 1;
                UpdateBackgroundMenu();
                InvalidateRect(m_main, nullptr, TRUE);
            }
            break;
        }
        case ID_BACKGROUND_FILL:
            m_bgMode = 1;
            UpdateBackgroundMenu();
            InvalidateRect(m_main, nullptr, TRUE);
            break;
        case ID_BACKGROUND_CENTER:
            m_bgMode = 2;
            UpdateBackgroundMenu();
            InvalidateRect(m_main, nullptr, TRUE);
            break;
        case ID_BACKGROUND_TILE:
            m_bgMode = 3;
            UpdateBackgroundMenu();
            InvalidateRect(m_main, nullptr, TRUE);
            break;
        case ID_BACKGROUND_FI:
            m_bgMode = 4;
            UpdateBackgroundMenu();
            InvalidateRect(m_main, nullptr, TRUE);
            break;
        }
    }
    break;
case WM_SIZE:
{
    int newWidth = LOWORD(lParam);
    int newHeight = HIWORD(lParam);

    m_playerX = (newWidth - m_shipFrameWidth) / 2;
    m_playerY = newHeight - m_shipFrameHeight - 10;
    MoveWindow(m_player, m_playerX, m_playerY, m_shipFrameWidth, m_shipFrameHeight, TRUE);

    int margin = 50;  
    int cols = 11, rows = 2;
    int spacingX = (newWidth - 2 * margin - m_invaderFrameWidth) / (cols - 1);
    int spacingY = 60;

    for (size_t i = 0; i < m_enemies.size(); i++)
    {
        if (!m_enemies[i].active)
            continue;
        int row = (int)i / cols;
        int col = (int)i % cols;
        int newX = margin + col * spacingX;
        int newY = margin + row * spacingY;
        m_enemies[i].x = newX;
        m_enemies[i].y = newY;
        MoveWindow(m_enemies[i].hwnd, newX, newY, m_invaderFrameWidth, m_invaderFrameHeight, TRUE);
    }
    InvalidateRect(m_main, nullptr, TRUE);
    break;
    }
    case WM_TIMER:
    if (wParam == 1)
    {
        if (m_enemyMove >= 25)
            m_enemyDir = -1;
        else if (m_enemyMove <= -25)
            m_enemyDir = 1;
        m_enemyMove += m_enemyDir * 5;

        for (auto& enemy : m_enemies)
        {
            if (!enemy.active)
                continue;
            enemy.x += m_enemyDir * 5; 
            MoveWindow(enemy.hwnd, enemy.x, enemy.y, m_invaderFrameWidth, m_invaderFrameHeight, TRUE);

            SpriteData* esd = reinterpret_cast<SpriteData*>(GetWindowLongPtrW(enemy.hwnd, GWLP_USERDATA));
            if (esd)
            {
                esd->frameIndex = (esd->frameIndex + 1) % esd->totalFrames;
                InvalidateRect(enemy.hwnd, nullptr, TRUE);
            }
        }

        for (auto& b : m_bullets)
        {
            if (!b.active)
                continue;
            b.y -= 15;
            if (b.y < 0)
            {
                DestroyWindow(b.hwnd);
                b.active = false;
            }
            else
            {
                MoveWindow(b.hwnd, b.x, b.y, 5, 15, TRUE);
            }
        }

        SpriteData* psd = reinterpret_cast<SpriteData*>(GetWindowLongPtrW(m_player, GWLP_USERDATA));
        if (psd)
        {
            psd->frameIndex = (psd->frameIndex + 1) % psd->totalFrames;
            InvalidateRect(m_player, nullptr, TRUE);
        }

        for (auto& bullet : m_bullets)
        {
            if (!bullet.active)
                continue;
            RECT bulletRect;
            GetWindowRect(bullet.hwnd, &bulletRect);
            MapWindowPoints(nullptr, m_main, (LPPOINT)&bulletRect, 2);

            for (auto& enemy : m_enemies)
            {
                if (!enemy.active)
                    continue;
                RECT enemyRect;
                GetWindowRect(enemy.hwnd, &enemyRect);
                MapWindowPoints(nullptr, m_main, (LPPOINT)&enemyRect, 2);

                RECT overlap;
                if (IntersectRect(&overlap, &bulletRect, &enemyRect))
                {
                    m_score += 10;
                    enemy.active = false;
                    DestroyWindow(enemy.hwnd);
                    bullet.active = false;
                    DestroyWindow(bullet.hwnd);
                    InvalidateRect(m_main, nullptr, TRUE);
                    break; 
                }
            }
        }
       
        bool gameOver = true;
        for (auto& enemy : m_enemies)
        {
            if (enemy.active)
            {
                gameOver = false;
                break;
            }
        }
        if (gameOver)
        {
            KillTimer(m_main, 1);

            int finalScore = m_score;
            DialogBoxParamW(m_instance, MAKEINTRESOURCE(IDD_DIALOG), m_main, GameOverDlgProc, reinterpret_cast<LPARAM>(&finalScore));
            reset_game();
            SetTimer(m_main, 1, 50, nullptr);
        }
    }
    return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(window, &ps);
        RECT rc;
        GetClientRect(window, &rc);
        if (m_bgImage == nullptr || m_bgMode == 0)
        {
            HBRUSH hbrBackground = CreateSolidBrush(m_bgColor);
            FillRect(hdc, &rc, hbrBackground);
            DeleteObject(hbrBackground);
        }
        else
        {
            HDC hdcMem = CreateCompatibleDC(hdc);
            HBITMAP oldBmp = (HBITMAP)SelectObject(hdcMem, m_bgImage);
            BITMAP bm;
            GetObject(m_bgImage, sizeof(bm), &bm);

            switch (m_bgMode)
            {
            case 1: 
                StretchBlt(hdc, 0, 0, rc.right, rc.bottom,
                    hdcMem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
                break;
            case 2: 
            {
                int x = (rc.right - bm.bmWidth) / 2;
                int y = (rc.bottom - bm.bmHeight) / 2;
                BitBlt(hdc, x, y, bm.bmWidth, bm.bmHeight, hdcMem, 0, 0, SRCCOPY);
                break;
            }
            case 3:
            {
                for (int y = 0; y < rc.bottom; y += bm.bmHeight)
                {
                    for (int x = 0; x < rc.right; x += bm.bmWidth)
                    {
                        BitBlt(hdc, x, y, bm.bmWidth, bm.bmHeight, hdcMem, 0, 0, SRCCOPY);
                    }
                }
                break;
            }
            case 4: 
            {
                double scaleX = (double)rc.right / bm.bmWidth;
                double scaleY = (double)rc.bottom / bm.bmHeight;
                double scale = std::min(scaleX, scaleY);
                int newWidth = (int)(bm.bmWidth * scale);
                int newHeight = (int)(bm.bmHeight * scale);
                int x = (rc.right - newWidth) / 2;
                int y = (rc.bottom - newHeight) / 2;
                StretchBlt(hdc, x, y, newWidth, newHeight,
                    hdcMem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
                break;
            }
            default:
                StretchBlt(hdc, 0, 0, rc.right, rc.bottom,
                    hdcMem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
                break;
            }
            SelectObject(hdcMem, oldBmp);
            DeleteDC(hdcMem);
        }
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 0, 0)); 

        std::wstringstream ss;
        ss << L"Score: " << m_score;
        std::wstring scoreText = ss.str();

        TextOutW(hdc, 10, rc.bottom - 30, scoreText.c_str(), (int)scoreText.size());

        EndPaint(window, &ps);
    }
    return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

Game::Game(HINSTANCE instance)
    : m_instance(instance),
    m_main(nullptr),
    m_player(nullptr),
    m_enemyDir(1),
    m_enemyMove(0),
    m_playerX(0),
    m_playerY(0),
    m_shipSprite(nullptr),
    m_invaderSprite(nullptr),
    m_shipFrameIndex(0),
    m_shipFrameWidth(50),
    m_shipFrameHeight(50),
    m_shipTotalFrames(4),
    m_invaderFrameIndex(0),
    m_invaderFrameWidth(50),
    m_invaderFrameHeight(40),
    m_invaderTotalFrames(4),
    m_score(0),
    m_bgColor(RGB(135, 206, 235)),
    m_bgImage(nullptr),
    m_bgMode(0) 
{
    if (!register_class())
        throw std::runtime_error("Failed to register main window class");
    if (!register_child_class())
        throw std::runtime_error("Failed to register child window class");
    if (!register_bullet_class())
        throw std::runtime_error("Failed to register bullet window class");

    m_main = create_window();
    if (!m_main)
        throw std::runtime_error("Failed to create main window");

    HMENU hMenu = LoadMenuW(m_instance, MAKEINTRESOURCE(IDR_MENU1));
    if (hMenu)
    {
        SetMenu(m_main, hMenu);
    }
    else
    {
        MessageBoxW(nullptr, L"Failed to load menu", L"Error", MB_OK | MB_ICONERROR);
    }

    SetWindowLongPtr(m_main, GWL_EXSTYLE, GetWindowLongPtr(m_main, GWL_EXSTYLE) | WS_EX_LAYERED);

    int posX = (GetSystemMetrics(SM_CXSCREEN) - 800) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - 600) / 2;
    SetWindowPos(m_main, nullptr, posX, posY, 800, 600, SWP_NOZORDER);

    ShowWindow(m_main, SW_SHOW);
    UpdateWindow(m_main);

    RECT rc;
    GetClientRect(m_main, &rc);
    int clientWidth = rc.right - rc.left;
    int clientHeight = rc.bottom - rc.top;
    m_playerX = (clientWidth - m_shipFrameWidth) / 2;
    m_playerY = clientHeight - m_shipFrameHeight - 10;

    SpriteData* playerSpriteData = new SpriteData;
    playerSpriteData->sprite = nullptr; 
    playerSpriteData->frameIndex = 0;
    playerSpriteData->frameWidth = m_shipFrameWidth;
    playerSpriteData->frameHeight = m_shipFrameHeight;
    playerSpriteData->totalFrames = m_shipTotalFrames;

    m_player = CreateWindowExW(0,
        s_child_class_name.c_str(),
        L"",
        WS_CHILD | WS_VISIBLE,
        m_playerX, m_playerY,
        m_shipFrameWidth, m_shipFrameHeight,
        m_main,
        nullptr,
        m_instance,
        playerSpriteData);
    if (!m_player)
        throw std::runtime_error("Failed to create player window");

    int startX = 50;
    int startY = 50;
    int spacingX = 60;
    int spacingY = 60;
    for (int row = 0; row < 2; ++row)
    {
        for (int col = 0; col < 11; ++col)
        {
            Enemy e;
            e.x = startX + col * spacingX;
            e.y = startY + row * spacingY;
            e.active = true;

            SpriteData* enemySpriteData = new SpriteData;
            enemySpriteData->sprite = nullptr; 
            enemySpriteData->frameIndex = 0;
            enemySpriteData->frameWidth = m_invaderFrameWidth;
            enemySpriteData->frameHeight = m_invaderFrameHeight;
            enemySpriteData->totalFrames = m_invaderTotalFrames;

            e.hwnd = CreateWindowExW(0,
                s_child_class_name.c_str(),
                L"",
                WS_CHILD | WS_VISIBLE,
                e.x, e.y,
                m_invaderFrameWidth, m_invaderFrameHeight,
                m_main,
                nullptr,
                m_instance,
                enemySpriteData);
            if (!e.hwnd)
                throw std::runtime_error("Failed to create enemy window");
            m_enemies.push_back(e);
        }
    }

    m_shipSprite = (HBITMAP)LoadImageW(m_instance, L"ShipSprite.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    if (!m_shipSprite)
        throw std::runtime_error("Failed to load ShipSprite.bmp");

    m_invaderSprite = (HBITMAP)LoadImageW(m_instance, L"InvaderSprite.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    if (!m_invaderSprite)
        throw std::runtime_error("Failed to load InvaderSprite.bmp");

    {
        SpriteData* psd = reinterpret_cast<SpriteData*>(GetWindowLongPtrW(m_player, GWLP_USERDATA));
        if (psd) psd->sprite = m_shipSprite;
    }
    for (auto& enemy : m_enemies)
    {
        SpriteData* esd = reinterpret_cast<SpriteData*>(GetWindowLongPtrW(enemy.hwnd, GWLP_USERDATA));
        if (esd) esd->sprite = m_invaderSprite;
    }

    SetTimer(m_main, 1, 50, nullptr);
}

int Game::run(int show_command)
{
    ShowWindow(m_main, show_command);
    SetFocus(m_main);  
    HACCEL hAccel = LoadAccelerators(m_instance, MAKEINTRESOURCE(IDR_ACCELERATOR1));
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(m_main, hAccel, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
