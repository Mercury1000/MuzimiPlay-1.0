#include "muzimiplayer.h"
#include "ui_muzimiplayer.h"
#include <QGraphicsDropShadowEffect>
#include <QPixmap>
#include "util.h"

MuzimiPlayer::MuzimiPlayer(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MuzimiPlayer)
{
    ui->setupUi(this);
    initUI();
    connectSignalAndSlot();
}

MuzimiPlayer::~MuzimiPlayer()
{
    instance = nullptr;
    delete ui;
}

MuzimiPlayer * MuzimiPlayer::instance =nullptr;
MuzimiPlayer *MuzimiPlayer::getInstance()
{
    if(instance==nullptr)
    {
        instance = new MuzimiPlayer();
    }
    return instance;
}

void MuzimiPlayer::initUI()
{
    //去除窗口边框
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    //设置窗口图标
    setWindowIcon(QIcon(":/images/homePage/logo.ico"));

    //添加阴影效果
    QGraphicsDropShadowEffect* dropshadow = new QGraphicsDropShadowEffect(this);
    dropshadow->setColor(Qt::black);
    dropshadow->setOffset(0,0);
    dropshadow->setBlurRadius(5);
    //this->setGraphicsEffect(dropshadow);
    ui->MuzimiPlayerBg->setGraphicsEffect(dropshadow);

    //设置页面切换按钮
    ui->homePageBtn->setTextColor("#3b4b38");
    ui->myPageBtn->setTextColor("#999999");
    ui->sysPageBtn->setTextColor("#999999");

    ui->homePageBtn->setIconAndTitle(":/images/homePage/homepage_checked.png","首页",HomePage);
    ui->myPageBtn->setIconAndTitle(":/images/homePage/mypage.png","我的",MyPage);
    ui->sysPageBtn->setIconAndTitle(":/images/homePage/syspage.png","系统",AdminPage);
}

void MuzimiPlayer::connectSignalAndSlot()
{
    connect(ui->minBtn,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->quitBtn,&QPushButton::clicked,this,&QWidget::close);

    connect(ui->homePageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    connect(ui->myPageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    connect(ui->sysPageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    //我的页面点击上传视频后切换到上传视频页面
    connect(ui->myPage,&MyselfWidget::switchUploadVideoPage,this,&MuzimiPlayer::onSwitchPage);
    //上传视频提交后切换回我的页面
    connect(ui->uploadVideo,&UploadVideoPage::switchMySelfPage,this,&MuzimiPlayer::onSwitchPage);
}

void MuzimiPlayer::resetSwitchButtonInfo(int pageId)
{
    QList<pageSwitchButton*> pageBtns = findChildren<pageSwitchButton*>();
    for(auto& pageBtn : pageBtns)
    {
        if(pageBtn->PageId()!=pageId)
        {
            pageBtn->setTextColor("#999999");
        }
        else pageBtn->setTextColor("#3b4b38");
    }

    if(pageId == HomePage)
    {
        ui->homePageBtn->setIcon(":/images/homePage/homepage_checked.png");
        ui->myPageBtn->setIcon(":/images/homePage/mypage.png");
        ui->sysPageBtn->setIcon(":/images/homePage/syspage.png");
    }
    else if(pageId == MyPage)
    {
        ui->homePageBtn->setIcon(":/images/homePage/homepage.png");
        ui->myPageBtn->setIcon(":/images/homePage/mypage_checked.png");
        ui->sysPageBtn->setIcon(":/images/homePage/syspage.png");
    }
    else if(pageId == AdminPage)
    {
        ui->homePageBtn->setIcon(":/images/homePage/homepage.png");
        ui->myPageBtn->setIcon(":/images/homePage/mypage.png");
        ui->sysPageBtn->setIcon(":/images/homePage/syspage_checked.png");
    }
    else
    {
        LOG() << "未知页面";
    }
}

void MuzimiPlayer::mousePressEvent(QMouseEvent *event)
{
    QPoint point = event->position().toPoint();

    //判断按下位置是否在窗口head内,且按下的是左键时
    if(ui->head->geometry().contains(point))
    {
        if(event->button() == Qt::LeftButton)
        {
            dragPos = event->globalPosition().toPoint() - geometry().topLeft();
            return;
        }
    }
    //else，让父类的函数处理
    QWidget::mousePressEvent(event);
}

void MuzimiPlayer::onSwitchPage(int pageId)
{
    ui->stackedWidget->setCurrentIndex(pageId);
    resetSwitchButtonInfo(pageId);
    LOG() << pageId << "按钮被点击";
}

void MuzimiPlayer::mouseMoveEvent(QMouseEvent *event)
{
    QPoint point = event->position().toPoint();

    if(ui->head->geometry().contains(point))
    {
        if(event->buttons() & Qt::LeftButton)
        {
            move(event->globalPosition().toPoint()-dragPos);
            return;
        }
    }

}

