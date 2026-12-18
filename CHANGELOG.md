# 更新日志 (CHANGELOG)

本项目为 SpeedyNote 的本地定制分支（作者原项目 + 插件/mod 支持），版本号沿用本分支自己的命名：上一版 1.2，本版 1.3。

## 1.3 — 本次定制改动（2026-12-18）

> 这一版由本地定制产生，相对上游原版 / 相对上一版，主要加入「编译期 Mod 宿主」与「GitHub 同步」能力，并做一处务实的启动微优化。

### 新增：编译期 Mod 宿主（SpeedyNote-PluginHost）
- 打开 `SPEEDYNOTE_MODS` 编译开关（默认 OFF → 本分支编译脚本显式设为 ON），程序内置 Mod 宿主，可挂载同步 Mod。
- 首页（Launcher）搜索按钮下方新增「设置」入口，无需先打开笔记即可进入设置。

### 新增：GitHub 同步后端（SpeedyNote-SyncMod）
- 同步平台新增「GitHub（仓库同步）」，可把笔记本以 commit 形式同步到自己的 GitHub 仓库（类似 Obsidian Git 的思路）。
- 支持配置：用户名/组织、仓库名、分支、访问令牌（PAT，密码框输入）、仓库内子目录。
- 上传用 Contents API（带 sha 做更新冲突检测），下载/列目录走 Contents API；空仓库/子目录首次同步按空列表成功处理。
- 令牌只在本机 QSettings（注册表）保存，运行时作为 `Authorization: Bearer` 头发送，从不写入源码或仓库。

### 优化（务实、非夸大）
- `applyWindowsPalette()` 中 `isWindows11()` / `isWindowsDarkMode()` 由重复查询改为各缓存一次，减少启动时的注册表读取与版本字符串解析。
- 说明：这是微秒级优化，用户不可感知；**没有**“启动快 100 倍 / 负担小 100 倍”的效果。原项目是几十万行成熟 Qt 代码，重写“去屎山”风险极高，故未做破坏性重构。
- 修复两处编译期缺陷：`GitHubBackend::upload()` 的 lambda 捕获遗漏、`SyncSettingsUI` 中 `labelForField()` 在 Qt6 下的类型不匹配（`QLabel*` → `QWidget*`），使 `SPEEDYNOTE_MODS=ON` 可正常编译通过。

### 文档
- `mods/如何制作Mod.md`：说明本程序 Mod 的真实机制（编译期静态链接，非 Minecraft 式拖入即装）。
- `mods/如何安装Mod（大白话版）.md`：面向普通用户的安装步骤。
- `mods/编译环境搭建与部署.md`：MSYS2 + Qt6 环境搭建、全 D 盘安装、编译部署步骤。
- `mods/GitHub同步配置（软件内·大白话版）.md`：软件内 GitHub 同步的配置说明。

## 版本说明
- 本分支版本号独立命名：1.2 → 1.3。原作者上游项目的版本线（如 1.6.x）与本分支无关，不作顺延。
