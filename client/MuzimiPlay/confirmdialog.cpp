#include "confirmdialog.h"
#include "muzimiplayer.h"
#include <QFrame>
#include <QPushButton>

ConfirmDialog::ConfirmDialog(QWidget *parent)
    :QDialog(parent)
{
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(1450,860);

    MuzimiPlayer* player = MuzimiPlayer::getInstance();
    QPoint point = player->mapToGlobal(QPoint(0,0));
    move(point);

    //遮罩层
    QWidget* bg = new QWidget(this);
    bg->setObjectName("bg");
    bg->setFixedSize(this->size());
    bg->setStyleSheet("#bg{background-color:rgba(0,0,0,0.3);}");

    //窗口区域
    QFrame* frame = new QFrame(this);
    frame->setObjectName("container");
    frame->move(546,346);
    frame->setFixedSize(358,169);
    //窗口文本
    textLabel = new QLabel(frame);
    textLabel->setStyleSheet("color:#000000");
    textLabel->move(115, 40);

    // 确定和取消按钮
    QPushButton* confirmBtn = new QPushButton("确认", frame);
    confirmBtn->setObjectName("confirmBtn");
    QPushButton* cancelBtn = new QPushButton("取消", frame);
    cancelBtn->setObjectName("cancelBtn");
    confirmBtn->setFixedSize(100, 38);
    confirmBtn->move(194, 111);
    connect(confirmBtn, &QPushButton::clicked, this, [=]{
        isConfirm = true;
        close();
    });
    cancelBtn->setFixedSize(100, 38);
    cancelBtn->move(64, 111);
    connect(cancelBtn, &QPushButton::clicked, this, [=]{
        isConfirm = false;
        close();
    });

    frame->setStyleSheet("#container{background-color:#FFFFFF;"
                         "border-radius:10px;}"
                         "#container *{font-size:16px;"
                         "font-family:微软雅黑;}"
                         "#confirmBtn{background-color:#d5e8cf;color:#FFFFFF;"
                         "border:none;border-radius:8px;}"
                         "#confirmBtn:hover{background-color:#4C9C14;}"
                         "#confirmBtn:pressed{background-color:#468E12;}"
                         "#cancelBtn{background-color:#FFFFFF;color:#4a7549;"
                         "border:1px solid #BCF0B4;border-radius:8px;}"
                         "#cancelBtn:hover{background-color:#BCF0B4;"
                         "border:1px solid #B0E3A9;}"
                         "#cancelBtn:pressed{background-color:#B0E3A9;"
                         "border:1px solid #ACCAA9;}");
}

bool ConfirmDialog::IsConfirm() const
{
    return isConfirm;
}

void ConfirmDialog::setText(const QString &text)
{
    textLabel->setText(text);
}
