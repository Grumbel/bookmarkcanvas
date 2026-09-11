#include <QApplication>
#include "CanvasView.h"
#include "Icons.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("bookmarkcanvas");
    QApplication::setApplicationDisplayName("Bookmark Canvas");
    QApplication::setOrganizationName("bookmarkcanvas");
#ifndef BOOKMARKCANVAS_VERSION
#define BOOKMARKCANVAS_VERSION "0.1.0"
#endif
    QApplication::setApplicationVersion(QStringLiteral(BOOKMARKCANVAS_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("bookmarkcanvas"));

    const QIcon appIcon = Icons::application();
    if (!appIcon.isNull())
        QApplication::setWindowIcon(appIcon);

    MainWindow window;
    window.show();

    return QApplication::exec();
}
