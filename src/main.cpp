#include <QObject>
#include <QApplication>

#include "core/defines.h"
#include "core/CommandLineOptions.h"
#include "core/ui/MainWindow.h"

#include "main.h"

int main(int argc, char *argv[]){
    QCoreApplication::setApplicationName(potomPridumayu::appName);
    QCoreApplication::setOrganizationName(potomPridumayu::orgName);
    QCoreApplication::setApplicationVersion(potomPridumayu::version);

    QGuiApplication::setApplicationDisplayName(potomPridumayu::appName);
    QGuiApplication::setDesktopFileName(potomPridumayu::appName);

    QApplication app(argc, argv);
    

    MainWindow w;
    w.show();
    w.setObjectName(potomPridumayu::appName);
    return app.exec();
}