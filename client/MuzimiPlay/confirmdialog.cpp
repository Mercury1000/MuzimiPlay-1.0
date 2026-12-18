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
    bg->setStyleSheet("#bg{background-color:rgba(25,44,25,0.3);}");

    //窗口区域
    QFrame* frame = new QFrame(this);
    frame->setObjectName("container");
    frame->move(546,346);
    frame->setFixedSize(358,169);
    //窗口文本
    textLabel = new QLabel(frame);
    textLabel->setStyleSheet("color:#222222;font-size:16px;");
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
                         "border-radius:16px;}"
                         "#container *{font-size:14px;"
                         "font-family:微软雅黑;}"
                         "#confirmBtn{background-color:#4A7549;color:#FFFFFF;"
                         "border:none;border-radius:19px;}"
                         "#confirmBtn:hover{background-color:#538452;}"
                         "#confirmBtn:pressed{background-color:#3F643F;}"
                         "#confirmBtn:disabled{background-color:#E5EADF;color:#C8C8C8;}"
                         "#cancelBtn{background-color:transparent;color:#424940;"
                         "border:none;border-radius:19px;}"
                         "#cancelBtn:hover{background-color:#E5EADF;}"
                         "#cancelBtn:pressed{background-color:#D3D8CE;}");
}

bool ConfirmDialog::IsConfirm() const
{
    return isConfirm;
}

void ConfirmDialog::setText(const QString &text)
{
    textLabel->setText(text);
}
