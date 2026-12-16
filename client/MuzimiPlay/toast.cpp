#include "toast.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QApplication>
#include <QScreen>
#include <QPointer>

Toast::Toast(const QString &text)
{
    initUI(text);
    //定义定时器：2s后窗口自动关闭
    QTimer* timer = new QTimer(this);
    connect(timer,&QTimer::timeout,this,[=]{
        timer->stop();
        this->close();
        this->deleteLater();
    });
    timer->start(2000);
}

Toast::Toast(const QString &text, QWidget *widget)
{
    initUI(text);
    //定义定时器：2s后窗口自动关闭
    QTimer* timer = new QTimer(this);
    QPointer<QWidget> widgetGuard = widget;
    connect(timer,&QTimer::timeout,this,[=]{
        timer->stop();
        this->close();
        this->deleteLater();

        if(widgetGuard){
            widgetGuard->show();
        }
    });
    timer->start(2000);
}

void Toast::showMessage(const QString &text)
{
    Toast* toast = new Toast(text);
    toast->show();
}

void Toast::showMessage(const QString &text, QWidget *widget)
{
    Toast* toast = new Toast(text,widget);
    toast->show();
}

void Toast::initUI(const QString &text)
{
    //1.去除窗口标题，设置背景透明
    //Qt::Tool :窗口浮动在主窗口，不会在任务栏显示新窗口图标
    setWindowFlags(Qt::FramelessWindowHint|Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(800,60);

    //2.窗口添加背景
    QWidget* toastBg = new QWidget(this);
    toastBg->setFixedSize(800,60);
    toastBg->setStyleSheet("background-color:rgba(102,102,102,0.4);"
                           "border-radius: 4px;");

    //3.添加界面布局器
    QVBoxLayout* layout = new QVBoxLayout(toastBg);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    toastBg->setLayout(layout);

    //添加Label显示提示文本
    QLabel* label = new QLabel(toastBg);
    label->setText(text);
    label->setAlignment(Qt::AlignCenter);
    //设置控件大小策略为Expanding：随父窗口大小扩展
    label->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    label->setStyleSheet("font-family: 微软雅黑;"
                         "font-size:14px;"
                         "color:#FFFFFF;");

    layout->addWidget(label);

    //4. 把窗口位置放在屏幕中间偏下的位置
    QScreen * screen =QApplication::primaryScreen();
    int width = screen->size().width();
    int height = screen->size().height();
    int x = (width - this->width())/2;
    int y = height - this->height()-90;
    move(x,y);
}
