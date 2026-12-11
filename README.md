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

| 主程序构建 | 接口版本 | Qt | 编译器 | 运行时 |
|---|---|---|---|---|
| build 4（v1.2.31-4） | `2` | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |
| build 3（v1.2.31-3） | `1` | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |

同一行里的组合是必须一致的：插件用 build 4 的工具链编译，就可以把 `api_version()` 当成 `2` 来用。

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

#### 版本 1 —— 基本信息与界面

| 方法 | 说明 |
|---|---|
| `api_version()` | 接口版本，当前为 `2`（见下方「版本历史」） |
| `main_window()` | 主窗口指针 |
| `CurrentTrack()` | 当前曲目（`StrawberryTrackInfo`：标题/艺术家/专辑/路径/时长/是否含内嵌歌词） |
| `PositionMs()` / `IsPlaying()` | 播放进度与状态 |
| `SeekToMs(ms)` | 跳转 |
| `AddMenu(title)` | 往菜单栏添加自定义菜单 |
| `AddDockWidget(title, widget, area)` | 添加停靠面板（**插件 UI 的主要载体**） |
| `RemoveDockWidget(dock)` | 移除停靠面板 |
| `DataDirectory()` / `ApplicationDirectory()` | 数据目录（放着 `strawberry.db` 的那个）/ 程序目录 |

#### 版本 2 —— 播放控制、音量、播放队列（追加）

| 方法 | 说明 |
|---|---|
| `PlayPause()` / `Play()` / `Pause()` / `Stop()` | 播放控制 |
| `Next()` / `Previous()` | 上一首 / 下一首 |
| `Volume()` / `SetVolume(0-100)` | 读 / 写音量，越界值由宿主截断 |
| `IsMuted()` / `SetMuted(bool)` | 读 / 写静音。**幂等**，不同于 `Player::Mute()` 的切换语义 |
| `QueueCount()` | 当前播放列表的曲目数 |
| `QueueCurrentIndex()` | 正在播放的行号，无曲目时为 `-1` |
| `QueueItemAt(index, &info)` | 读取第 `index` 行的曲目信息，成功返回 `true` |
| `PlayQueueIndex(index)` | 从第 `index` 行开始播放 |

> 有了版本 2，插件可以做完整的遥控界面（播放/暂停/切歌/音量/读队列），不再只能「看状态 + seek」。

#### 版本历史与兼容

| `api_version()` | 内容 | 起始版本 |
|---|---|---|
| `1` | 初始接口：曲目信息、进度、seek、菜单、停靠面板 | build 3 |
| `2` | 追加播放控制、音量、播放队列（14 个函数，全部在末尾） | build 4 |

- **v1 插件在 v2 宿主上继续可用** —— 新函数全部追加在类末尾，旧函数的 vtable 下标不变
- **v2 插件在 v1 宿主上** 会读到 `api_version() == 1`，应据此降级或拒绝加载
- 版本 2 的新函数在头文件里**自带空实现**：宿主实现了这些槽位但没覆盖时，调用只是没反应，不会崩。但 v1 宿主**根本没有这些槽位**，所以跨大版本仍然必须先看 `api_version()`
- `StrawberryTrackInfo` 的**布局永不改变**；将来要加字段时改用「调用方传指针」的写法（`QueueItemAt()` 就是这么做的）

### `Application*` 参数

`Initialize` 的第一个参数暴露了主程序的内部类型，**跨版本稳定性较差**。除非你确实需要访问播放器、曲库等深度接口，否则**优先只用 `StrawberryPluginHost`**。

## ABI 稳定性承诺

插件要能跨版本继续工作，主程序承诺：

1. **接口只增不改** —— `strawberryplugin.h` 的虚函数**永不删除、永不重排、永不改签名**；新能力一律**追加到末尾**
2. **IID 版本化** —— `org.strawberrymusicplayer.StrawberryPlugin/1.0` 中的 `1.0` 是接口版本；只有破坏性变更才升到 `/2.0`，届时旧插件会被判定为不兼容而非崩溃
3. **插件不链接主程序** —— 只依赖抽象接口，宿主能力运行时注入
4. **`api_version()` 可自检** —— 插件可以主动检查并选择拒绝加载

> ⚠️ **已知变更**：build 1/2 的接口是 `Initialize(Application*)`，build 3 起为 `Initialize(Application*, StrawberryPluginHost*)`。x64 调用约定下旧插件仍能加载（多余参数被忽略），但**拿不到 host**。用旧头文件编译的插件请重新编译。
>
> ✅ **build 4 不需要重新编译**：它只是把 14 个新虚函数追加到 `StrawberryPluginHost` 末尾并让 `api_version()` 返回 `2`。为 build 3 编译的插件（含歌词插件）**原样可用**，只是拿不到版本 2 的新能力。

## 隐私与安全

- 插件以**主程序同等权限**运行，可以读写文件、访问网络。**只安装你信任的插件**
- 插件目录不会被主程序的发布包包含 —— 插件是独立分发的
- 本仓库不含任何用户数据、账号信息或 API 密钥
- 若插件要保存数据，请使用 `host->DataDirectory()` 下的**子目录**，不要写到程序目录
  （`DataDirectory()` 返回的就是放着 `strawberry.db` 的那个目录，主程序自己也在用它）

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

| Application build | Interface | Qt | Compiler | Runtime |
|---|---|---|---|---|
| build 4 (v1.2.31-4) | `2` | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |
| build 3 (v1.2.31-3) | `1` | 6.12.1 | MinGW-w64 GCC 16.2 | UCRT64 |

## The interfaces

`StrawberryPlugin` is what every plugin implements (`Name`, `Description`,
`Version`, `Initialize`, `Shutdown`, optional `CreateWidget`).

`StrawberryPluginHost` is the **stable boundary**: plugins never link against
the application, they reach the UI and playback state through it.

**Version 1** — information and UI: `api_version()`, `main_window()`,
`CurrentTrack()`, `PositionMs()`, `IsPlaying()`, `SeekToMs()`, `AddMenu()`,
`AddDockWidget()` / `RemoveDockWidget()`, `DataDirectory()`,
`ApplicationDirectory()`.

**Version 2** — playback control, volume and queue (appended):

| Method | Meaning |
|---|---|
| `PlayPause()` / `Play()` / `Pause()` / `Stop()` | transport control |
| `Next()` / `Previous()` | skip tracks |
| `Volume()` / `SetVolume(0-100)` | read / write volume; the host clamps |
| `IsMuted()` / `SetMuted(bool)` | read / write mute. **Idempotent**, unlike `Player::Mute()`, which toggles |
| `QueueCount()` | number of rows in the playlist shown in the player |
| `QueueCurrentIndex()` | playing row, `-1` when nothing is loaded |
| `QueueItemAt(index, &info)` | read one row, returns `true` on success |
| `PlayQueueIndex(index)` | start playing row `index` |

With version 2 a plugin can implement a complete remote control (play/pause,
skip, volume, queue listing) instead of only "read state and seek".

**Version history**

| `api_version()` | Contents | First shipped in |
|---|---|---|
| `1` | track info, position, seek, menus, dock widgets | build 3 |
| `2` | playback control, volume, queue — 14 functions, all appended | build 4 |

* A **v1 plugin keeps working on a v2 host**: everything new is appended, so
  the vtable indices of the old functions do not move
* A **v2 plugin on a v1 host** reads `api_version() == 1` and should degrade or
  refuse to load
* The new functions carry inline no-op defaults in the header, so a host that
  does not implement one of them makes the call a no-op instead of crashing
* The layout of `StrawberryTrackInfo` **never changes**; if extra fields are
  ever needed they are passed through a caller-supplied pointer, which is
  exactly what `QueueItemAt()` does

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
keys. Store plugin data in a **subdirectory** of `host->DataDirectory()`, not in
the install directory — that directory is the one holding `strawberry.db`, which
the application itself uses.

## Licence

GPL-3.0-or-later, same as Strawberry. Derived plugins must be GPL-3.0-or-later
as well.
