#include <QApplication>
#include "CanvasView.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("bookmarkcanvas");
    QApplication::setOrganizationName("bookmarkcanvas");

    MainWindow window;
    window.show();

    return QApplication::exec();
}
