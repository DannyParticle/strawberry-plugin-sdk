**简体中文** | [English](#english)

# Strawberry Plugin SDK

Windows 版 Strawberry 音乐播放器的**插件开发材料**：接口头文件、最小示例工程、构建模板。

> 本仓库与 Strawberry 官方无关。主程序（社区构建版）在：
> <https://github.com/DannyParticle/strawberry-community-build>

---

## 这是什么

Strawberry 支持通过插件扩展功能 —— 新功能做成插件即可，**不需要重新编译主程序**。插件是一个普通的 Qt 插件 DLL，放进主程序的 `plugins\` 目录，重启即加载。

本仓库提供：

| 路径 | 内容 |
|---|---|
| `include/strawberryplugin.h` | 插件接口定义（唯一需要包含的头文件） |
| `example/` | 可直接编译的最小示例插件 |
| `LICENSE` | GPL-3.0（与主程序一致） |

## 快速开始

```bash
cd example
cmake -S . -B build -G Ninja \
      -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64" \
      -DSTRAWBERRY_PLUGIN_SDK="../include"
cmake --build build
```

产物 `build/myplugin.dll` → 复制到 `<Strawberry 安装目录>\plugins\` → 重启 Strawberry。

菜单栏会出现「Example Plugin」，点「Show current track」可以显示当前播放的曲目。

## 兼容性要求

**插件的 Qt 版本、编译器、CRT 必须与主程序一致**，否则加载失败（`QPluginLoader` 会报找不到模块）。

| 主程序构建 | Qt | 编译器 | 运行时 |
|---|---|---|---|
| build 3（v1.2.31-3） | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |

推荐直接用 MSYS2 UCRT64 环境编译：

```bash
pacman -S mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-qt6-base
```

## 接口说明

### `StrawberryPlugin`

每个插件必须实现的接口：

| 方法 | 说明 |
|---|---|
| `Name()` / `Description()` / `Version()` | 显示在「插件 → 插件管理器」里的信息 |
| `Initialize(Application *app, StrawberryPluginHost *host)` | 加载时调用；返回 `false` 会被卸载 |
| `Shutdown()` | 卸载前调用，用于清理 |
| `CreateWidget(QWidget *parent)` | 可选，返回插件主界面 |

### `StrawberryPluginHost` — **推荐使用的稳定边界**

插件**不链接主程序**，所有对主程序的操作都通过这个接口：

| 方法 | 说明 |
|---|---|
| `api_version()` | 接口版本，当前为 `1`。保留用于将来检测不兼容 |
| `main_window()` | 主窗口指针 |
| `CurrentTrack()` | 当前曲目（`StrawberryTrackInfo`：标题/艺术家/专辑/路径/时长/是否含内嵌歌词） |
| `PositionMs()` / `IsPlaying()` | 播放进度与状态 |
| `SeekToMs(ms)` | 跳转 |
| `AddMenu(title)` | 往菜单栏添加自定义菜单 |
| `AddDockWidget(title, widget, area)` | 添加停靠面板（**插件 UI 的主要载体**） |
| `RemoveDockWidget(dock)` | 移除停靠面板 |
| `DataDirectory()` / `ApplicationDirectory()` | 数据目录 / 程序目录 |

### `Application*` 参数

`Initialize` 的第一个参数暴露了主程序的内部类型，**跨版本稳定性较差**。除非你确实需要访问播放器、曲库等深度接口，否则**优先只用 `StrawberryPluginHost`**。

## ABI 稳定性承诺

插件要能跨版本继续工作，主程序承诺：

1. **接口只增不改** —— `strawberryplugin.h` 的虚函数**永不删除、永不重排、永不改签名**；新能力一律**追加到末尾**
2. **IID 版本化** —— `org.strawberrymusicplayer.StrawberryPlugin/1.0` 中的 `1.0` 是接口版本；只有破坏性变更才升到 `/2.0`，届时旧插件会被判定为不兼容而非崩溃
3. **插件不链接主程序** —— 只依赖抽象接口，宿主能力运行时注入
4. **`api_version()` 可自检** —— 插件可以主动检查并选择拒绝加载

> ⚠️ **已知变更**：build 1/2 的接口是 `Initialize(Application*)`，build 3 起为 `Initialize(Application*, StrawberryPluginHost*)`。x64 调用约定下旧插件仍能加载（多余参数被忽略），但**拿不到 host**。用旧头文件编译的插件请重新编译。

## 隐私与安全

- 插件以**主程序同等权限**运行，可以读写文件、访问网络。**只安装你信任的插件**
- 插件目录不会被主程序的发布包包含 —— 插件是独立分发的
- 本仓库不含任何用户数据、账号信息或 API 密钥
- 若插件要保存数据，请使用 `host->DataDirectory()` 下的子目录，不要写到程序目录

## 许可

GPL-3.0-or-later，与 Strawberry 主程序一致。衍生插件也必须是 GPL-3.0-or-later。

---

# English

## What this is

Development material for **Strawberry (Windows community build)** plugins: the
interface header, a minimal example project and a build template.

> Unofficial. The application itself lives at
> <https://github.com/DannyParticle/strawberry-community-build>.

A plugin is an ordinary Qt plugin DLL. Drop it into the application's
`plugins\` directory and restart Strawberry — **no need to rebuild the
application itself**.

## Quick start

```bash
cd example
cmake -S . -B build -G Ninja \
      -DCMAKE_PREFIX_PATH="C:/msys64/ucrt64" \
      -DSTRAWBERRY_PLUGIN_SDK="../include"
cmake --build build
```

Copy `build/myplugin.dll` into `<Strawberry install dir>\plugins\` and restart.
A menu "Example Plugin" appears in the menu bar.

## Compatibility

The plugin's **Qt version, compiler and CRT must match the application** or it
will fail to load.

| Application build | Qt | Compiler | Runtime |
|---|---|---|---|
| build 3 (v1.2.31-3) | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |

## The interfaces

`StrawberryPlugin` is what every plugin implements (`Name`, `Description`,
`Version`, `Initialize`, `Shutdown`, optional `CreateWidget`).

`StrawberryPluginHost` is the **stable boundary**: plugins never link against
the application, they reach the UI and playback state through it —
`main_window()`, `CurrentTrack()`, `PositionMs()`, `IsPlaying()`, `SeekToMs()`,
`AddMenu()`, `AddDockWidget()` / `RemoveDockWidget()`, `DataDirectory()`,
`ApplicationDirectory()`.

The `Application*` argument of `Initialize` exposes internal types and is the
part most likely to change with upstream releases — **prefer
`StrawberryPluginHost`**.

## ABI stability

1. The interface **only grows**: virtual functions are never removed, reordered
   or re-signed; new capabilities are appended
2. The IID is versioned (`.../1.0`); breaking changes bump it to `/2.0` so old
   plugins are reported as incompatible rather than crashing
3. Plugins do not link the application
4. `api_version()` lets a plugin self-check and refuse to load

## Privacy and security

Plugins run with the same privileges as the application — **only install
plugins you trust**. This repository contains no user data, credentials or API
keys. Store plugin data under `host->DataDirectory()`, not in the install
directory.

## Licence

GPL-3.0-or-later, same as Strawberry. Derived plugins must be GPL-3.0-or-later
as well.
