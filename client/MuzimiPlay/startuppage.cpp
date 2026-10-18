#include "startuppage.h"
#include <QLabel>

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
}

void StartupPage::startTimer()
{
    QTimer* timer = new QTimer(this);
    connect(timer,&QTimer::timeout,this,[=]()
            {
                timer->stop();
                this->close();
            });
    timer->start(2000);
}
