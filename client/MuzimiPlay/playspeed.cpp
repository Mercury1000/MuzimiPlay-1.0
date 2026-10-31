#include "playspeed.h"
#include "ui_playspeed.h"
#include <QButtonGroup>

PlaySpeed::PlaySpeed(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PlaySpeed)
{
    ui->setupUi(this);
    //使用 Tool 类型而不是 Popup：弹窗由鼠标悬停控制，不抢占鼠标
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    //四档互斥，当前档高亮；默认 1.0 与 PlayerPage 初始倍速一致
    QButtonGroup* speedGroup = new QButtonGroup(this);
    for(QPushButton* btn : {ui->speed20,ui->speed15,ui->speed10,ui->speed05})
    {
        btn->setCheckable(true);
        speedGroup->addButton(btn);
    }
    ui->speed10->setChecked(true);

    connect(ui->speed20,&QPushButton::clicked,this,&PlaySpeed::onPlay20SpeedClicked);
    connect(ui->speed15,&QPushButton::clicked,this,&PlaySpeed::onPlay15SpeedClicked);
    connect(ui->speed10,&QPushButton::clicked,this,&PlaySpeed::onPlay10SpeedClicked);
    connect(ui->speed05,&QPushButton::clicked,this,&PlaySpeed::onPlay05SpeedClicked);
}

PlaySpeed::~PlaySpeed()
{
    delete ui;
}

void PlaySpeed::onPlay20SpeedClicked()
{
    emit setPlaySpeed(2.0);
}

void PlaySpeed::onPlay15SpeedClicked()
{
    emit setPlaySpeed(1.5);
}

void PlaySpeed::onPlay10SpeedClicked()
{
    emit setPlaySpeed(1.0);
}

void PlaySpeed::onPlay05SpeedClicked()
{
    emit setPlaySpeed(0.5);
}
