#include <windows.h>
#include <mmsystem.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <random>
#include <algorithm>
#include <utility>

#pragma comment(lib, "winmm.lib")

std::atomic<bool> g_running{true};
std::atomic<bool> g_enabled{false};
std::atomic<int>  g_target{0};          // 0停止 1左键 2右键
int g_minDelay = 40, g_maxDelay = 66;   // 默认 15~25 CPS
bool midDown = false, leftDown = false, rightDown = false;

void SendClick(int btn) {
    INPUT in[2] = {};
    in[0].type = in[1].type = INPUT_MOUSE;
    in[0].mi.dwFlags = (btn == 1) ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN;
    in[1].mi.dwFlags = (btn == 1) ? MOUSEEVENTF_LEFTUP   : MOUSEEVENTF_RIGHTUP;
    SendInput(2, in, sizeof(INPUT));
}

void ClickerThread() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(g_minDelay, g_maxDelay);
    while (g_running) {
        int t = g_target.load();
        if (g_enabled && t) {
            SendClick(t);
            Sleep(dist(rng));
        } else {
            Sleep(5);
        }
    }
}

LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && !(((MSLLHOOKSTRUCT*)lp)->flags & LLMHF_INJECTED)) {
        switch (wp) {
        case WM_MBUTTONDOWN: midDown   = true;  break;
        case WM_MBUTTONUP:   midDown   = false; break;
        case WM_LBUTTONDOWN: leftDown  = true;  break;
        case WM_LBUTTONUP:   leftDown  = false; break;
        case WM_RBUTTONDOWN: rightDown = true;  break;
        case WM_RBUTTONUP:   rightDown = false; break;
        }
        int t = 0;
        if (midDown && leftDown != rightDown) t = leftDown ? 1 : 2;
        g_target = t;
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && wp == WM_KEYDOWN) {
        DWORD vk = ((KBDLLHOOKSTRUCT*)lp)->vkCode;
        if (vk == VK_F6) {
            bool on = !g_enabled;
            g_enabled = on;
            std::cout << (on ? "[ON]\n" : "[OFF]\n");
        } else if (vk == VK_ESCAPE) {
            g_running = false;
            PostQuitMessage(0);
        }
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

int main() {
    int minCps = 0, maxCps = 0;
    std::cout << "MIN CPS: "; std::cin >> minCps;
    std::cout << "MAX CPS: "; std::cin >> maxCps;

    if (minCps > 0 && maxCps > 0) {
        if (minCps > maxCps) std::swap(minCps, maxCps);
        g_minDelay = std::max(1, 1000 / maxCps);
        g_maxDelay = std::max(g_minDelay, 1000 / minCps);
    } else {
        std::cout << "Invalid input, using default 15~25 CPS.\n";
    }
    std::cout << "Delay: " << g_minDelay << "~" << g_maxDelay << " ms\n"
              << "F6: ON/OFF | Mid+Left: spam left | Mid+Right: spam right | ESC: exit\n\n";

    HHOOK mHook = SetWindowsHookEx(WH_MOUSE_LL, MouseHook, nullptr, 0);
    HHOOK kHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardHook, nullptr, 0);
    if (!mHook || !kHook) {
        std::cerr << "Hook failed! Try running as admin.\n";
        if (mHook) UnhookWindowsHookEx(mHook);
        if (kHook) UnhookWindowsHookEx(kHook);
        return 1;
    }

    timeBeginPeriod(1);
    std::thread clicker(ClickerThread);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    UnhookWindowsHookEx(mHook);
    UnhookWindowsHookEx(kHook);
    g_running = false;
    clicker.join();
    timeEndPeriod(1);
    return 0;
}