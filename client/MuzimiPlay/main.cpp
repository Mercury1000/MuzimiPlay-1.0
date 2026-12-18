#include "muzimiplayer.h"
#include "startuppage.h"
#include <QApplication>
#include <QMessageBox>
#include <QSharedMemory>
#include <QStyleFactory>
#include <QFont>
#include <QFile>
//#include "./test/TestHttp.h"

int main(int argc, char *argv[])
{
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::Round);

    QApplication a(argc, argv);
    a.setStyle(QStyleFactory::create("Fusion"));

    //UI美化：圆润中文字体栈（缺失时逐级安全回退，不改默认字号）
    QFont appFont = a.font();
    appFont.setFamilies({"MiSans", "HarmonyOS Sans SC", "HYWenHei",
                         "Microsoft YaHei UI", "Microsoft YaHei"});
    a.setFont(appFont);

    //UI美化：全局主题QSS（滚动条/ToolTip/菜单/系统弹窗，局部样式仍以各控件为准）
    QFile qssFile(":/theme.qss");
    if(qssFile.open(QIODevice::ReadOnly | QIODevice::Text))
        a.setStyleSheet(QString::fromUtf8(qssFile.readAll()));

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
