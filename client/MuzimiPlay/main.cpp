#include "muzimiplayer.h"
#include "startuppage.h"
#include <QApplication>
#include <QMessageBox>
#include <QSharedMemory>
#include <QStyleFactory>
//#include "./test/TestHttp.h"

int main(int argc, char *argv[])
{
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::Round);

    QApplication a(argc, argv);
    a.setStyle(QStyleFactory::create("Fusion"));

    QSharedMemory sharedMemory("MuzimiPlay");
    if(sharedMemory.attach())
    {
        QMessageBox::information(nullptr,"MuzimiPlay提示","MuzimiPlay已经在运行...");
        return 0;
    }
    sharedMemory.create(1);

    //先创建启动页，以模态对话框方式显示
    StartupPage StartupPage;
    StartupPage.startTimer();
    StartupPage.exec();

    MuzimiPlayer* w =MuzimiPlayer::getInstance();
    w->show();w->raise();w->activateWindow();
    if(StartupPage.offline)
        w->showOfflineHint();

    return QApplication::exec();;
}
