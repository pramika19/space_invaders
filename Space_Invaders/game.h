#pragma once
#include <windows.h>
#include <string>
#include <vector>

struct Bullet {
    HWND hwnd;
    int x;
    int y;
    bool active;
};

struct Enemy {
    HWND hwnd;
    int x;
    int y;
    bool active;
};

class Game
{
private:
    bool register_class();
    bool register_child_class();
    bool register_bullet_class(); 
    static std::wstring const s_class_name;
    static std::wstring const s_child_class_name;
    static LRESULT CALLBACK window_proc_static(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    LRESULT window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    HWND create_window();

    HINSTANCE m_instance;
    HWND m_main;

    HWND m_player;
    int m_playerX;
    int m_playerY;

    std::vector<Enemy> m_enemies;
    int m_enemyDir;
    int m_enemyMove;

    std::vector<Bullet> m_bullets;

    HBITMAP m_shipSprite;
    HBITMAP m_invaderSprite;

    int m_shipFrameIndex;
    int m_shipFrameWidth;
    int m_shipFrameHeight;
    int m_shipTotalFrames;

    int m_invaderFrameIndex;
    int m_invaderFrameWidth;
    int m_invaderFrameHeight;
    int m_invaderTotalFrames;

    void reset_game();
    COLORREF m_bgColor;
    HBITMAP m_bgImage;
    int m_bgMode;
    void UpdateBackgroundMenu();

    int m_score;

public:
    Game(HINSTANCE instance);
    int run(int show_command);
};
