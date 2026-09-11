#include "Icons.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QStandardPaths>
#include <QStyle>
#include <QSvgRenderer>

#ifndef BOOKMARKCANVAS_DATADIR
#define BOOKMARKCANVAS_DATADIR ""
#endif

namespace {

QStringList candidateDataRoots()
{
    QStringList roots;

    const QByteArray env = qgetenv("BOOKMARKCANVAS_DATADIR");
    if (!env.isEmpty())
        roots << QString::fromLocal8Bit(env);

    const QString compiled = QString::fromUtf8(BOOKMARKCANVAS_DATADIR);
    if (!compiled.isEmpty())
        roots << compiled;

    // Dev: XDG_DATA_DIRS may point at <source>/data (nix develop shellHook).
    const QStringList xdg = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    for (const QString &p : xdg)
        roots << p;

    // Relative to the running binary (uninstalled build next to a copied data/).
    const QString appDir = QCoreApplication::applicationDirPath();
    if (!appDir.isEmpty()) {
        roots << appDir + "/../share/bookmarkcanvas";
        roots << appDir + "/data";
        roots << appDir + "/../data";
    }

    roots.removeDuplicates();
    return roots;
}

QIcon iconFromSvgFile(const QString &path)
{
    if (!QFileInfo::exists(path))
        return {};

    // Prefer Qt's SVG icon engine when the plugin is available.
    {
        const QIcon native(path);
        if (!native.isNull() && !native.availableSizes().isEmpty())
            return native;
    }

    QSvgRenderer renderer(path);
    if (!renderer.isValid())
        return {};

    QIcon icon;
    for (int s : {16, 22, 24, 32, 48, 64, 96, 128}) {
        QPixmap pm(s, s);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        renderer.render(&p);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QString findActionsSvg(const QString &stem)
{
    const QString rel = QStringLiteral("icons/actions/%1.svg").arg(stem);
    for (const QString &root : candidateDataRoots()) {
        const QString path = QDir(root).filePath(rel);
        if (QFileInfo::exists(path))
            return path;
        // Installed share root is often .../share; actions live under
        // .../share/bookmarkcanvas/icons/actions or next to hicolor.
        const QString alt = QDir(root).filePath(QStringLiteral("bookmarkcanvas/") + rel);
        if (QFileInfo::exists(alt))
            return alt;
    }
    return {};
}

QString findAppSvg()
{
    const QStringList rels = {
        QStringLiteral("icons/hicolor/scalable/apps/bookmarkcanvas.svg"),
        QStringLiteral("bookmarkcanvas/icons/hicolor/scalable/apps/bookmarkcanvas.svg"),
    };
    for (const QString &root : candidateDataRoots()) {
        for (const QString &rel : rels) {
            const QString path = QDir(root).filePath(rel);
            if (QFileInfo::exists(path))
                return path;
        }
    }
    return {};
}

} // namespace

namespace Icons {

QString dataDir()
{
    const QStringList roots = candidateDataRoots();
    for (const QString &root : roots) {
        if (QFileInfo::exists(QDir(root).filePath(
                QStringLiteral("icons/hicolor/scalable/apps/bookmarkcanvas.svg"))))
            return root;
        if (QFileInfo::exists(QDir(root).filePath(
                QStringLiteral("bookmarkcanvas/icons/hicolor/scalable/apps/bookmarkcanvas.svg"))))
            return QDir(root).filePath(QStringLiteral("bookmarkcanvas"));
    }
    return roots.isEmpty() ? QString() : roots.first();
}

QIcon action(const QString &themeName, const QString &bundledStem)
{
    const QIcon theme = QIcon::fromTheme(themeName);
    if (!theme.isNull() && !theme.availableSizes().isEmpty())
        return theme;

    const QString stem = bundledStem.isEmpty() ? themeName : bundledStem;
    const QString path = findActionsSvg(stem);
    const QIcon bundled = iconFromSvgFile(path);
    if (!bundled.isNull())
        return bundled;

    return theme; // may still be a null icon
}

QIcon application()
{
    const QIcon theme = QIcon::fromTheme(QStringLiteral("bookmarkcanvas"));
    if (!theme.isNull() && !theme.availableSizes().isEmpty())
        return theme;

    const QIcon bundled = iconFromSvgFile(findAppSvg());
    if (!bundled.isNull())
        return bundled;

    return theme;
}

} // namespace Icons
