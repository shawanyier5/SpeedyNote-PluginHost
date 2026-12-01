#pragma once

// ============================================================================
// ModManagerUI - Mod 包管理器设置页 (库 A / 编译期 Mod)
// ============================================================================
// 只在 SPEEDYNOTE_MODS 打开时参与编译；原版 SpeedyNote 行为完全不变。
//
// 说明：本派生版仍采用编译期静态 Mod（同步等功能已编进 exe），这里不加载
// 动态代码，只提供一个方便管理 Mod 分发包的界面：
//   - 包统一放在 speedynote.exe 同目录的 mods/ 文件夹
//   - 支持 .zip / .gz / .tgz 压缩包
//   - 安装（从外部复制进来）、启用/禁用、清理缓存、删除
// 启用/禁用通过给文件加/去 .disabled 后缀实现，不修改包内容。
// ============================================================================

#include <QString>

class QTabWidget;
class QWidget;

namespace ModManagerUI {

// 返回与 speedynote.exe 同目录的 mods 文件夹绝对路径（不存在时自动创建）
QString modsDirectory();

// 往设置面板追加"Mod"页；编译期 Mod 关闭时本文件不参与编译
void addModTab(QTabWidget* tabWidget, QWidget* parent = nullptr);

} // namespace ModManagerUI
