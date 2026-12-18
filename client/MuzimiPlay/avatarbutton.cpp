#include "avatarbutton.h"

MyPushButton::MyPushButton(QWidget *parent)
    : QPushButton(parent)
{
}

void MyPushButton::setClickedStatus(bool enable)
{
    clickedStatus = enable;
}

void MyPushButton::mousePressEvent(QMouseEvent *event)
{
    if(clickedStatus)
        QPushButton::mousePressEvent(event);
}

AvatarButton::AvatarButton(QWidget *parent)
    : MyPushButton(parent)
{
    mask= new QLabel(this);
    mask->hide();
    mask->setObjectName("mask");
    mask->setGeometry(0,0,60,60);
    mask->setStyleSheet("#mask{"
                        "color:#FFFFFF;"
                        "font-size:12px;"
                        "background-color:rgba(25, 44, 25, 0.5);"
                        "border-radius: 30px;}");
    mask->setAlignment(Qt::AlignCenter);
    mask->setText("修改头像");
}

void AvatarButton::enterEvent(QEnterEvent *event)
{
    (void)event;
    if(isShow)
    {
        mask->show();
    }
}

void AvatarButton::leaveEvent(QEvent *event)
{
    mask->hide();
}

void AvatarButton::changeMode(bool flag)
{
    isShow =flag;
}


