#include "bulletscreenitem.h"
#include "QHBoxLayout"

BulletScreenItem::BulletScreenItem(QWidget *parent)
    :QFrame(parent)
{
    setFixedHeight(38);
    QHBoxLayout *layout = new QHBoxLayout(this);
    setLayout(layout);

    textLabel = new QLabel(this);
    textLabel->setStyleSheet("font-family : 微软雅黑;"
                        "font-size : 18px;"
                        "color : #FFFFFF;"
                        "border : none;");
    textLabel->adjustSize();
    layout->addWidget(textLabel);
    layout->setContentsMargins(10, 4, 10, 4);
}

void BulletScreenItem::setBulletScreenText(const QString &text)
{
    textLabel->setText(text);
    textLabel->adjustSize();
}

void BulletScreenItem::showBorder()
{
    this->setStyleSheet("BulletScreenItem{"
                        "border : 1px solid #FFFFFF;"
                        "border-radius : 19px;}");
}

void BulletScreenItem::setBulletScreenAniMation(double startTime, double duration)
{
    //构造时布局还没跑，先按 sizeHint 定宽，否则 travel 会按默认宽度算，弹幕飞不完就停
    adjustSize();
    this->startTime = startTime;
    this->duration = duration > 0 ? duration : 1;
    trackWidth = parentWidget()->width();
    travel = trackWidth + width();
    show();
}

void BulletScreenItem::updatePosition(double now)
{
    double progress = (now - startTime) / duration;
    //飞完就自清，用 deleteLater 避免在调用方的 findChildren 遍历里析构
    if(progress >= 1.0)
    {
        deleteLater();
        return;
    }
    //还没到出发时刻的，停在轨道右边界外等着
    if(progress < 0) progress = 0;

    move(qRound(trackWidth - progress*travel), 0);
}

double BulletScreenItem::clearanceTime(double gap) const
{
    return startTime + (width() + gap)*duration/travel;
}
