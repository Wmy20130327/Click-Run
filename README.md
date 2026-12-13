# ClickRun

一个基于 Windows 低级钩子的鼠标连点器（Auto Clicker）。通过组合按键触发自动点击，支持自定义 CPS（每秒点击次数）范围，并以随机延迟模拟真人操作。

## 功能特点

- **组合键触发**：按住 `鼠标中键` + `左键`（或 `右键`）即可对相应按键进行连点，松开即停止
- **可配置 CPS**：启动时可输入最小/最大 CPS，程序自动换算为随机延迟区间（毫秒）
- **随机延迟**：每次点击的间隔在设定范围内随机，行为更自然
- **全局开关**：`F6` 一键开启/关闭连点功能
- **高精度定时**：使用 `timeBeginPeriod(1)` 提升系统定时器精度
- **静态链接**：MinGW 构建下静态链接 GCC / libstdc++，生成的 exe 无需额外运行时依赖

## 使用说明

| 操作 | 效果 |
| --- | --- |
| 启动后按提示输入 | 设置最小 / 最大 CPS（无效输入则回退到默认 15~25 CPS） |
| `F6` | 开启 / 关闭连点 |
| `中键 + 左键` 同时按下 | 自动连续点击左键 |
| `中键 + 右键` 同时按下 | 自动连续点击右键 |
| 松开组合键 | 停止连点 |
| `ESC` | 退出程序 |

> 注意：程序使用全局键盘/鼠标低级钩子，若安装失败请以管理员身份运行。注入的点击事件会被自动过滤（`LLMHF_INJECTED`），不会触发自触发循环。

## 构建

### 环境要求

- CMake ≥ 3.20
- C++20 编译器（推荐 MinGW-w64 / GCC）
- Windows 平台（依赖 `windows.h` 与 `winmm`）

### 编译步骤

```bash
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

构建产物为 `build/ClickRun.exe`。

也可以直接使用 g++ 单文件编译：

```bash
g++ -std=c++20 -O2 ClickRun-main.cpp -o ClickRun.exe -lwinmm -static-libgcc -static-libstdc++
```

## 项目结构

```
ClickRun/
├── CMakeLists.txt      # CMake 构建脚本
├── ClickRun-main.cpp   # 全部源代码（单文件实现）
└── README.md
```

## 技术实现

- `SendInput`：发送鼠标按下/抬起事件
- `SetWindowsHookEx(WH_MOUSE_LL / WH_KEYBOARD_LL)`：全局低级钩子监听组合键与热键
- `std::atomic` + 工作线程：无锁状态同步，点击逻辑在独立线程中运行
- `std::mt19937` + 均匀分布：生成随机点击延迟

## 许可

未指定许可证。
