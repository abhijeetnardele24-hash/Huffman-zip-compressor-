#include <QApplication>
#include <QFont>

#include "gui/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("HuffZip Pro");
    app.setOrganizationName("HuffZip");
    QFont appFont;
    appFont.setFamilies({"SF Pro Text", "SF Pro Display", ".AppleSystemUIFont", "Helvetica Neue", "Segoe UI Variable Text", "Segoe UI"});
    appFont.setPointSize(10);
    app.setFont(appFont);

    MainWindow window;
    window.show();
    return app.exec();
}
