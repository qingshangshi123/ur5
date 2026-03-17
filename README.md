# 🤖 UR5 Digital Twin (UR5 数字孪生控制软件)

![Platform](https://img.shields.io/badge/Platform-Windows%20x64-blue)
![Qt](https://img.shields.io/badge/Qt-6.7.3-green)
![Boost](https://img.shields.io/badge/Boost-1.87.0-orange)
![Build](https://img.shields.io/badge/Build-CMake-lightgrey)

本项目是一个基于 **Qt 6 (C++)** 和 **Universal Robots RTDE** 接口开发的 UR5 机械臂数字孪生控制软件。它实现了与真实机器人的实时数据同步、状态可视化及运动控制功能。

> **⚠️ 核心兼容性说明**：
> 本项目集成的 `3rdparty/ur_rtde` 驱动库已经过**深度修改**，以适配最新的 **Boost 1.87+** 版本（修复了 `io_service` 和 `resolver::query` 接口被废弃的问题）。
> **请勿**直接使用官方原始源码覆盖该目录，否则将导致编译失败。

---

## 🛠️ 环境依赖 (Prerequisites)

在开始之前，请确保你的开发环境满足以下要求：

### 1. 基础工具
- **操作系统**: Windows 10 / 11 (x64)
- **编译器**: Visual Studio 2022 (推荐) 或 2019 (需安装 C++ 桌面开发组件)(Visual Studio 的版本最好在2022，2026版本可能无法运行)
- **CMake**: 3.20 或更高版本
- **PowerShell**: 用于运行自动化构建脚本

### 2. Qt 6 环境
请使用 Qt Maintenance Tool 安装 **Qt 6.7.3**，并务必勾选以下组件：
- [x] **Qt 6.7.3** -> **MSVC 2019 64-bit** (或 MSVC 2022)
- [x] **Qt 6.7.3** -> **Additional Libraries** -> **Qt 3D** (核心组件，必须安装)
- [x] **Qt 6.7.3** -> **Qt Shader Tools**

### 3. 第三方库 (vcpkg)
本项目使用 `vcpkg` 管理 Boost 依赖：
1. 安装并集成 vcpkg：(vcpkg需要安装在“UR5_DigitalTwin-main”项目文件夹外)
   ```powershell
   git clone [https://github.com/microsoft/vcpkg](https://github.com/microsoft/vcpkg)
   .\vcpkg\bootstrap-vcpkg.bat
   .\vcpkg\vcpkg integrate install
2. **安装 Boost 依赖** (必须使用 x64-windows 版本)：
   ```powershell
   .\vcpkg\vcpkg install boost:x64-windows
   （在安装过程中可能出现某一boost无法安装的情况，可能原因为使用VPN链接但Windows本身权限未允许打开网络设置--代理--打开代理）
## 🚀 快速开始 (Build & Run)

本项目提供了一键自动化脚本 `build.ps1`，它会自动处理 CMake 配置、编译、以及运行时 DLL 环境挂载。

### 1. 克隆项目

```bash
git clone https://github.com/YourUsername/UR5_DigitalTwin.git
cd UR5_DigitalTwin
```

### 2. 配置路径 (首次运行前)

打开项目根目录下的 `CMakeUserPresets.json` 文件。  
请**务必修改**以下两行路径，使其匹配你电脑上的实际安装位置：

```json
{
  "cacheVariables": {
    "//_COMMENT_1": "修改为你的 vcpkg 脚本路径",
    "CMAKE_TOOLCHAIN_FILE": "D:/CLion_ws/vcpkg/scripts/buildsystems/vcpkg.cmake",

    "//_COMMENT_2": "修改为你的 Qt MSVC 路径",
    "CMAKE_PREFIX_PATH": "E:/QT/6.7.3/msvc2019_64"
  }
}
```

### 3. 一键编译并运行

在项目根目录下打开 PowerShell，执行以下命令：

**编译并直接启动程序：**

```powershell
.\build.ps1 -Run
```

**清理缓存并重新构建（如果遇到 CMake 报错，请用这个）：**

```powershell
.\build.ps1 -Clean -Run
```

> ✨ **自动化功能说明**  
> 脚本会自动检测并将 **Qt** 和 **ur_rtde** 的 DLL 路径临时添加到系统的 `PATH` 环境变量中。  
> 这意味着你不需要手动拷贝任何 DLL 文件，也能正常运行程序。

---

## 🔧 技术细节与修改记录

### 关于 ur_rtde 与 Boost 1.87 的适配

官方 `ur_rtde` (v1.6.0) 基于旧版 Boost ASIO 编写。由于 vcpkg 安装的是最新版 Boost (1.87+)，旧接口已被移除。我们对 `3rdparty/ur_rtde` 源码做了以下关键修改：

#### 1. 头文件与类名替换

- `#include <boost/asio/io_service.hpp>` → `<boost/asio/io_context.hpp>`  
- `boost::asio::io_service` → `boost::asio::io_context`  

#### 2. TCP Resolver 重构

**问题：** Boost 1.87 移除了 `tcp::resolver::query` 对象。  
**修复：** 修改为直接传参模式。

```cpp
// 旧写法 (已废弃)
tcp::resolver::query query(host, port);
resolver.resolve(query);

// 新写法 (本项目)
resolver.resolve(host, port);
```

**涉及文件：**

- `src/rtde.cpp`  
- `src/dashboard_client.cpp`  
- `src/script_client.cpp`  
- `src/robotiq_gripper.cpp`  

---

## 📂 目录结构

```text
UR5_DigitalTwin/
├── 3rdparty/             # 第三方库源码
│   └── ur_rtde/          # 魔改版机器人驱动库（请勿覆盖）
├── src/                  # 项目源代码
│   └── main.cpp          # 入口文件
├── build.ps1             # 自动化构建与运行脚本
├── CMakeLists.txt        # 主 CMake 配置
├── CMakeUserPresets.json # 本地环境配置（Qt / vcpkg 路径）
└── README.md             # 项目文档
```

---

## 📄 License

本项目代码遵循 **MIT License**。  
依赖库 `ur_rtde` 遵循其原始 MIT 协议。
