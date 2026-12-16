#include <QObject>
#include <QApplication>

#include "core/defines.h"
#include "core/CommandLineOptions.h"
#include "core/ui/MainWindow.h"

#include "main.h"

int main(int argc, char *argv[]){
    QCoreApplication::setApplicationName(TwelveToneLab::appName);
    QCoreApplication::setOrganizationName(TwelveToneLab::orgName);
    QCoreApplication::setApplicationVersion(TwelveToneLab::version);

    QGuiApplication::setApplicationDisplayName(TwelveToneLab::appName);
    QGuiApplication::setDesktopFileName(TwelveToneLab::appName);

    QApplication app(argc, argv);
    

    MainWindow w;
    w.show();
    w.setObjectName(TwelveToneLab::appName);
    return app.exec();
}