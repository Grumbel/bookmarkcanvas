#include <QApplication>
#include "CanvasView.h"
#include "Icons.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("bookmarkcanvas");
    QApplication::setApplicationDisplayName("Bookmark Canvas");
    QApplication::setOrganizationName("bookmarkcanvas");
    QApplication::setDesktopFileName(QStringLiteral("bookmarkcanvas"));

    const QIcon appIcon = Icons::application();
    if (!appIcon.isNull())
        QApplication::setWindowIcon(appIcon);

    MainWindow window;
    window.show();

    return QApplication::exec();
}
