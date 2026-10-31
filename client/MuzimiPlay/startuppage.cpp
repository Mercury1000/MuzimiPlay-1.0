#include "startuppage.h"
#include <QLabel>
#include "util.h"
#include "model/datacenter.h"

StartupPage::StartupPage(QDialog *parent)
    : QDialog(parent)
{
    // Qt::FramelessWindowHint：去掉窗口的边框，即没有标题栏
    // Qt::Tool：将窗口设置为工具窗口，图标不在标题栏显示
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);
    setFixedSize(1450,860);
    setStyleSheet("background-color : #FFFFFF");

    QLabel* imageLabel = new QLabel(this);
    imageLabel->setPixmap(QPixmap(":/images/startupPage/MuzimiPlay.png"));
    imageLabel->move(185, 127);

    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::loginTempUserDone,this,[=]
    {
        loginSuccess =true;
    });

}

void StartupPage::startTimer()
{
    QTimer* timer = new QTimer(this);
    auto dataCenter = model::DataCenter::getInstance();
    connect(timer,&QTimer::timeout,this,[=]()
            {
                if(loginSuccess)
                {
                    timer->stop();
                    this->close();
                }
                dataCenter->loginTempUserAsync();
                count++;
                if(count >=20)
                {
                    LOG() << "ERROR:服务器长时间未响应";
                    exit(1);
                }
            });
    timer->start(2000);
    dataCenter->loginTempUserAsync();
}
