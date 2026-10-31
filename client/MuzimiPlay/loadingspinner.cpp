#include "loadingspinner.h"
#include <QPainter>

LoadingSpinner::LoadingSpinner(QWidget *parent)
    : QWidget(parent, Qt::FramelessWindowHint | Qt::Dialog | Qt::WindowDoesNotAcceptFocus)
{
    //不抢焦点也不挡鼠标：否则空格快捷键和画面点击都会失效
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setFixedSize(56,56);

    timer = new QTimer(this);
    timer->setInterval(16);
    connect(timer,&QTimer::timeout,this,[this](){
        angle = (angle+6)%360;
        update();
    });
}

void LoadingSpinner::start()
{
    if(!timer->isActive())
        timer->start();
    show();
    raise();
}

void LoadingSpinner::stop()
{
    timer->stop();
    hide();
}

void LoadingSpinner::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(width()/2.0,height()/2.0);
    painter.rotate(angle);

    QPen pen(QColor(0x3b,0x69,0x39),4,Qt::SolidLine,Qt::RoundCap);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(QRectF(-13,-13,26,26),0,270*16);
}
