#include "ModManagerUI.h"

#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

namespace ModManagerUI {

QString modsDirectory()
{
    // exe 所在目录，保证跟 speedynote.exe 放在一起
    const QString dir = QCoreApplication::applicationDirPath() + QStringLiteral("/mods");
    QDir().mkpath(dir);
    return dir;
}

namespace {

// 一个 Mod 包的显示信息
struct PackageRow {
    QString filePath;       // 实际磁盘路径（可能带 .disabled 后缀）
    QString displayName;    // 去掉 .disabled 后的显示名
    bool enabled;
    qint64 size;
};

const QString kDisabledSuffix = QStringLiteral(".disabled");

bool isModArchive(const QString& fileName)
{
    const QString lower = fileName.toLower();
    return lower.endsWith(QStringLiteral(".zip"))
        || lower.endsWith(QStringLiteral(".gz"))
        || lower.endsWith(QStringLiteral(".tgz"));
}

QList<PackageRow> scanPackages()
{
    QList<PackageRow> rows;
    const QDir dir(modsDirectory());
    const QStringList entries = dir.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString& name : entries) {
        bool disabled = false;
        QString base = name;
        if (base.endsWith(kDisabledSuffix)) {
            disabled = true;
            base.chop(kDisabledSuffix.size());
        }
        if (!isModArchive(base))
            continue;

        PackageRow row;
        row.filePath = dir.absoluteFilePath(name);
        row.displayName = base;
        row.enabled = !disabled;
        row.size = QFileInfo(row.filePath).size();
        rows.append(row);
    }
    return rows;
}

QString humanSize(qint64 bytes)
{
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

QString cacheDirectory()
{
    return modsDirectory() + QStringLiteral("/.cache");
}

qint64 dirSize(const QString& path)
{
    QDir dir(path);
    if (!dir.exists())
        return 0;
    qint64 total = 0;
    const QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::Dirs
                                                  | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo& fi : files) {
        if (fi.isDir())
            total += dirSize(fi.absoluteFilePath());
        else
            total += fi.size();
    }
    return total;
}

void refreshList(QTreeWidget* tree, QLabel* status)
{
    tree->clear();
    const QList<PackageRow> rows = scanPackages();

    for (const PackageRow& row : rows) {
        QTreeWidgetItem* item = new QTreeWidgetItem(tree);
        item->setText(0, row.displayName);
        item->setText(1, row.enabled ? QStringLiteral("已启用") : QStringLiteral("已禁用"));
        item->setText(2, humanSize(row.size));
        item->setData(0, Qt::UserRole, row.filePath);
        item->setData(1, Qt::UserRole, row.enabled);
        if (!row.enabled) {
            item->setForeground(0, QColor(140, 140, 140));
            item->setForeground(1, QColor(140, 140, 140));
        }
    }

    const qint64 cacheBytes = dirSize(cacheDirectory());
    status->setText(
        QStringLiteral("Mod 包 %1 个（启用 %2 个）  ·  缓存 %3  ·  目录：%4")
            .arg(rows.size())
            .arg(std::count_if(rows.begin(), rows.end(), [](const PackageRow& r) { return r.enabled; }))
            .arg(humanSize(cacheBytes))
            .arg(modsDirectory()));
}

} // namespace

void addModTab(QTabWidget* tabWidget, QWidget* parent)
{
    if (!tabWidget)
        return;

    // 首次进入时确保 mods 文件夹存在
    modsDirectory();

    QWidget* tab = new QWidget(parent ? parent : tabWidget);
    QVBoxLayout* root = new QVBoxLayout(tab);

    QLabel* intro = new QLabel(
        QStringLiteral(
            "Mod 包统一放在 speedynote.exe 同目录的 mods 文件夹，支持 .zip / .gz / .tgz 压缩包。\n"
            "当前版本 Mod 为编译期内置，本页用于管理 Mod 分发包：安装、启用/禁用、清理缓存、删除。\n"
            "启用/禁用通过加 .disabled 后缀实现，不修改压缩包内容。"),
        tab);
    intro->setWordWrap(true);
    intro->setStyleSheet(QStringLiteral("color: #888;"));
    root->addWidget(intro);

    QTreeWidget* tree = new QTreeWidget(tab);
    tree->setColumnCount(3);
    tree->setHeaderLabels(QStringList() << QStringLiteral("Mod 包")
                                        << QStringLiteral("状态")
                                        << QStringLiteral("大小"));
    tree->header()->setStretchLastSection(false);
    tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tree->setRootIsDecorated(false);
    tree->setAlternatingRowColors(true);
    tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    root->addWidget(tree);

    QLabel* status = new QLabel(tab);
    root->addWidget(status);

    QHBoxLayout* buttons = new QHBoxLayout();

    QPushButton* installBtn = new QPushButton(QStringLiteral("安装..."), tab);
    QPushButton* toggleBtn = new QPushButton(QStringLiteral("启用/禁用"), tab);
    QPushButton* cleanBtn = new QPushButton(QStringLiteral("清理缓存"), tab);
    QPushButton* deleteBtn = new QPushButton(QStringLiteral("删除"), tab);
    QPushButton* openBtn = new QPushButton(QStringLiteral("打开文件夹"), tab);
    QPushButton* refreshBtn = new QPushButton(QStringLiteral("刷新"), tab);

    buttons->addWidget(installBtn);
    buttons->addWidget(toggleBtn);
    buttons->addWidget(cleanBtn);
    buttons->addWidget(deleteBtn);
    buttons->addStretch();
    buttons->addWidget(openBtn);
    buttons->addWidget(refreshBtn);
    root->addLayout(buttons);

    refreshList(tree, status);

    // 安装：从外部选择 zip/gz 复制到 mods 文件夹
    QObject::connect(installBtn, &QPushButton::clicked, tab, [tab, tree, status]() {
        const QStringList files = QFileDialog::getOpenFileNames(
            tab,
            QStringLiteral("选择 Mod 包（.zip / .gz / .tgz）"),
            modsDirectory(),
            QStringLiteral("Mod 包 (*.zip *.gz *.tgz);;所有文件 (*.*)"));
        if (files.isEmpty())
            return;

        int ok = 0;
        QStringList failed;
        for (const QString& src : files) {
            const QString name = QFileInfo(src).fileName();
            const QString dst = modsDirectory() + QLatin1Char('/') + name;
            if (QFile::exists(dst)) {
                const auto answer = QMessageBox::question(
                    tab,
                    QStringLiteral("文件已存在"),
                    QStringLiteral("mods 文件夹里已有 %1，要覆盖吗？").arg(name),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                if (answer != QMessageBox::Yes)
                    continue;
                QFile::remove(dst);
            }
            if (QFile::copy(src, dst))
                ++ok;
            else
                failed.append(name);
        }
        refreshList(tree, status);
        if (!failed.isEmpty()) {
            QMessageBox::warning(tab, QStringLiteral("安装失败"),
                                 QStringLiteral("以下文件复制失败：\n%1").arg(failed.join(QLatin1Char('\n'))));
        } else if (ok > 0) {
            QMessageBox::information(tab, QStringLiteral("安装完成"),
                                     QStringLiteral("已安装 %1 个 Mod 包。").arg(ok));
        }
    });

    // 启用/禁用：加/去 .disabled 后缀
    QObject::connect(toggleBtn, &QPushButton::clicked, tab, [tab, tree, status]() {
        const QList<QTreeWidgetItem*> selected = tree->selectedItems();
        if (selected.isEmpty()) {
            QMessageBox::information(tab, QStringLiteral("提示"),
                                     QStringLiteral("请先选中一个或多个 Mod 包。"));
            return;
        }
        int changed = 0;
        for (QTreeWidgetItem* item : selected) {
            const QString path = item->data(0, Qt::UserRole).toString();
            if (path.isEmpty() || !QFile::exists(path))
                continue;
            const bool enabled = item->data(1, Qt::UserRole).toBool();
            QString newPath;
            if (enabled) {
                newPath = path + kDisabledSuffix;   // 禁用
            } else {
                if (!path.endsWith(kDisabledSuffix))
                    continue;
                newPath = path;
                newPath.chop(kDisabledSuffix.size());  // 启用
            }
            if (QFile::exists(newPath)) {
                QMessageBox::warning(tab, QStringLiteral("无法切换"),
                                     QStringLiteral("目标文件已存在：%1").arg(newPath));
                continue;
            }
            if (QFile::rename(path, newPath))
                ++changed;
        }
        refreshList(tree, status);
        if (changed > 0)
            qInfo() << "[ModManager] toggled" << changed << "mod package(s)";
    });

    // 清理缓存：删除 mods/.cache
    QObject::connect(cleanBtn, &QPushButton::clicked, tab, [tab, tree, status]() {
        const QString cache = cacheDirectory();
        const qint64 bytes = dirSize(cache);
        if (bytes <= 0) {
            QMessageBox::information(tab, QStringLiteral("清理缓存"),
                                     QStringLiteral("当前没有 Mod 缓存。"));
            return;
        }
        const auto answer = QMessageBox::question(
            tab,
            QStringLiteral("清理缓存"),
            QStringLiteral("将删除 %1（%2）。\n只清理解压缓存，不会删除 Mod 包。确定吗？")
                .arg(cache).arg(humanSize(bytes)),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
        QDir(cache).removeRecursively();
        refreshList(tree, status);
        QMessageBox::information(tab, QStringLiteral("清理完成"),
                                 QStringLiteral("已释放 %1。").arg(humanSize(bytes)));
    });

    // 删除：删包 + 对应缓存
    QObject::connect(deleteBtn, &QPushButton::clicked, tab, [tab, tree, status]() {
        const QList<QTreeWidgetItem*> selected = tree->selectedItems();
        if (selected.isEmpty()) {
            QMessageBox::information(tab, QStringLiteral("提示"),
                                     QStringLiteral("请先选中一个或多个 Mod 包。"));
            return;
        }
        QStringList names;
        for (QTreeWidgetItem* item : selected)
            names.append(item->text(0));
        const auto answer = QMessageBox::question(
            tab,
            QStringLiteral("删除 Mod 包"),
            QStringLiteral("将从 mods 文件夹永久删除：\n%1\n\n确定吗？").arg(names.join(QLatin1Char('\n'))),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;

        int removed = 0;
        for (QTreeWidgetItem* item : selected) {
            const QString path = item->data(0, Qt::UserRole).toString();
            if (!path.isEmpty() && QFile::remove(path))
                ++removed;
        }
        refreshList(tree, status);
        QMessageBox::information(tab, QStringLiteral("删除完成"),
                                 QStringLiteral("已删除 %1 个 Mod 包。").arg(removed));
    });

    QObject::connect(openBtn, &QPushButton::clicked, tab, [tab]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(modsDirectory()));
    });
    QObject::connect(refreshBtn, &QPushButton::clicked, tab, [tree, status]() {
        refreshList(tree, status);
    });

    tabWidget->addTab(tab, QStringLiteral("Mod"));
}

} // namespace ModManagerUI
