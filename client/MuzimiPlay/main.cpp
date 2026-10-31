#include "muzimiplayer.h"
#include "startuppage.h"
#include <QApplication>
//#include "./test/TestHttp.h"

int main(int argc, char *argv[])
{
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::Round);

    QApplication a(argc, argv);

    //先创建启动页，以模态对话框方式显示
    StartupPage StartupPage;
    StartupPage.startTimer();
    StartupPage.exec();

    MuzimiPlayer* w =MuzimiPlayer::getInstance();
    w->show();
    int ret =QApplication::exec();
    delete MuzimiPlayer::getInstance();
    return ret;
}
