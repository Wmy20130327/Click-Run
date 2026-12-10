#include <windows.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <random>
#include <algorithm>

#pragma comment(lib, "winmm.lib")

std::atomic<bool> g_running{true};
std::atomic<bool> g_enabled{false};
std::atomic<int>  g_target{0}; // 0:停止, 1:左键, 2:右键
int g_minDelay = 40, g_maxDelay = 66;

// 状态标记
bool midDown = false, leftDown = false, rightDown = false;

void SendClick(int btn) {
    INPUT in[2] = {};
    in[0].type = in[1].type = INPUT_MOUSE;
    DWORD downFlag = (btn == 1) ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN;
    DWORD upFlag   = (btn == 1) ? MOUSEEVENTF_LEFTUP   : MOUSEEVENTF_RIGHTUP;

    in[0].mi.dwFlags = downFlag;
    in[1].mi.dwFlags = upFlag;
    SendInput(2, in, sizeof(INPUT));
}

void ClickerThread() {
    std::mt19937 rng(std::random_device{}());
    while (g_running) {
        if (g_enabled && g_target != 0) {
            std::uniform_int_distribution<int> dist(g_minDelay, g_maxDelay);
            SendClick(g_target);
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

        // 逻辑：中键按下 + (左键或右键其中之一按下)
        int t = 0;
        if (midDown && leftDown != rightDown) {
            t = leftDown ? 1 : 2;
        }
        g_target.store(t);
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && wp == WM_KEYDOWN) {
        DWORD vk = ((KBDLLHOOKSTRUCT*)lp)->vkCode;
        if (vk == VK_F6) {
            bool on = !g_enabled.load();
            g_enabled.store(on);
            std::cout << (on ? "[开启]\n" : "[关闭]\n");
        } else if (vk == VK_ESCAPE) {
            g_running = false;
            PostQuitMessage(0);
        }
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

int main() {
    // 设置 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    // 设置 CPS
    int minCps = 0, maxCps = 0;
    std::cout << "请输入最小 CPS: "; std::cin >> minCps;
    std::cout << "请输入最大 CPS: "; std::cin >> maxCps;

    if (minCps > 0 && maxCps > 0) {
        if (minCps > maxCps) std::swap(minCps, maxCps);
        // CPS 转 延迟(ms): delay = 1000 / cps
        g_minDelay = std::max(1, 1000 / maxCps);
        g_maxDelay = std::max(g_minDelay, 1000 / minCps);
    } else {
        std::cout << "输入无效，使用默认值 15~25 CPS。\n";
    }

    std::cout << "延迟范围: " << g_minDelay << "~" << g_maxDelay << " 毫秒\n"
              << "F6: 开关连点 | 中键+左/右键: 触发连点 | ESC: 退出程序\n";

    // 安装钩子
    HHOOK mHook = SetWindowsHookEx(WH_MOUSE_LL, MouseHook, nullptr, 0);
    HHOOK kHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardHook, nullptr, 0);

    if (!mHook || !kHook) {
        std::cerr << "钩子安装失败！请尝试以管理员身份运行。\n";
        return 1;
    }

    timeBeginPeriod(1); // 提高定时器精度
    std::thread clicker(ClickerThread);

    // 消息循环
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 清理资源
    UnhookWindowsHookEx(mHook);
    UnhookWindowsHookEx(kHook);
    g_running = false;
    clicker.join();
    timeEndPeriod(1);

    return 0;
}
