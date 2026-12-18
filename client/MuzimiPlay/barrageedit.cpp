#include "barrageedit.h"
#include "util.h"
#include <QResizeEvent>

BarrageEdit::BarrageEdit(QWidget *parent)
    :QLineEdit(parent)
{
    //设置编辑框属性
    setFixedHeight(32);
    setMinimumWidth(1030);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setPlaceholderText("发个友善的弹幕见证当下~");
    setMaxLength(30);
    //右侧预留发送按钮的位置，避免输入文字被按钮盖住
    setTextMargins(12,6,64,7);

    //初始化发送按钮
    sendBtn = new RipplePushButton(this);
    sendBtn->setFixedSize(58, 28);
    sendBtn->move(width()-sendBtn->width() - 2, 2);
    sendBtn->setText("发送");
    //按钮是输入框的子控件，默认会继承文本框的 I 形光标，这里显式改为手型
    sendBtn->setCursor(Qt::PointingHandCursor);
    sendBtn->setStyleSheet("QPushButton{background-color:#BCF0B4;"
                           "border-radius:14px;"
                           "font-family: 微软雅黑;"
                           "font-size : 14px;"
                           "color : #3B6939;}"
                           "QPushButton:hover{background-color:#B0E3A9;}"
                           "QPushButton:pressed{background-color:#ACCAA9;}"
                           "QPushButton:disabled{background-color:#E5EADF;"
                           "color:#C8C8C8;}");

    connect(sendBtn,&QPushButton::clicked,this,&BarrageEdit::onSendBtnClicked);
}

void BarrageEdit::resizeEvent(QResizeEvent *event)
{
    QLineEdit::resizeEvent(event);
    //输入框随窗口拉伸时，发送按钮始终贴在右侧
    sendBtn->move(width()-sendBtn->width() - 2, 2);
}

void BarrageEdit::onSendBtnClicked()
{
    emit sendBulletScreen(this->text());
}
