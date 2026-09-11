#pragma once

#include <QIcon>
#include <QString>

// Resolve toolbar / menu icons: FreeDesktop theme first, then bundled SVGs
// under BOOKMARKCANVAS_DATADIR (install) or the source-tree data/ layout
// (development via XDG_DATA_DIRS / relative paths).
namespace Icons {

// Theme name (e.g. "zoom-in") and optional bundled file stem under
// icons/actions/<stem>.svg (defaults to the same name).
QIcon action(const QString &themeName, const QString &bundledStem = QString());

// Application icon (hicolor scalable + theme name "bookmarkcanvas").
QIcon application();

// Absolute path to the installed or discovered data directory, or empty.
QString dataDir();

} // namespace Icons
