#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("SnapWrapDZ");
    app.setApplicationVersion("1.0");
    MainWindow w;
    w.showMaximized();
    return app.exec();
}
