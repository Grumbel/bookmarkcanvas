#include "CanvasView.h"
#include "Icons.h"
#include "version.h"

#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("bookmarkcanvas"));
    QApplication::setApplicationDisplayName(QStringLiteral("Bookmark Canvas"));
    QApplication::setOrganizationName(QStringLiteral("bookmarkcanvas"));
    QApplication::setOrganizationDomain(QStringLiteral("bookmarkcanvas.local"));
    QApplication::setApplicationVersion(QStringLiteral(BOOKMARKCANVAS_VERSION_STRING));
    QApplication::setDesktopFileName(QStringLiteral("bookmarkcanvas"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Endless-canvas bookmark manager with drag-and-drop thumbnails"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    const QIcon appIcon = Icons::application();
    if (!appIcon.isNull())
        QApplication::setWindowIcon(appIcon);

    MainWindow window;
    window.show();

    return QApplication::exec();
}
