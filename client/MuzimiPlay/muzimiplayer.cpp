#include "muzimiplayer.h"
#include "ui_muzimiplayer.h"
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QPixmap>
#include <QPainter>
#include <QCloseEvent>
#include "playerpage.h"
#include "model/datacenter.h"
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
    delete model::DataCenter::getInstance();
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

void MuzimiPlayer::showSystemPageBtn(bool isShow)
{
    if(isShow)
        ui->sysPageBtn->show();
    else
        ui->sysPageBtn->hide();
}

void MuzimiPlayer::showOfflineHint()
{
    if(offlineHint == nullptr)
    {
        offlineHint = new QLabel("网络不通，请检查网络连接后重试", ui->stackedWidget);
        offlineHint->setAlignment(Qt::AlignCenter);
        offlineHint->setStyleSheet("background-color:rgba(247,251,241,0.92);color:#666666;font-size:20px;");
    }
    offlineHint->setGeometry(ui->stackedWidget->rect());
    offlineHint->raise();
    offlineHint->show();
}

void MuzimiPlayer::initUI()
{
    //去除窗口边框
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);

    //设置窗口图标
    setWindowIcon(QIcon(":/images/homePage/logo.ico"));

    initShadowPatch();

    //设置页面切换按钮
    ui->homePageBtn->setTextColor("#3b4b38");
    ui->myPageBtn->setTextColor("#999999");
    ui->sysPageBtn->setTextColor("#999999");

    ui->homePageBtn->setIconAndTitle(":/images/homePage/homepage_checked.png","首页",HomePage);
    ui->myPageBtn->setIconAndTitle(":/images/homePage/mypage.png","我的",MyselfPage);
    ui->sysPageBtn->setIconAndTitle(":/images/homePage/syspage.png","系统",AdminPage);

    ui->homePageBtn->setCheckable(true);
    ui->myPageBtn->setCheckable(true);
    ui->sysPageBtn->setCheckable(true);

    ui->stackedWidget->setCurrentIndex(HomePage);
    ui->homePageBtn->setChecked(true);

    //检测用户是否为管理员
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->isBUser()) ui->sysPageBtn->show();
    else ui->sysPageBtn->hide();

    //返回按钮只在播放页头像跳转的导航态出现，默认隐藏
    ui->backBtn->raise();
    ui->backBtn->hide();
}

void MuzimiPlayer::connectSignalAndSlot()
{
    connect(ui->minBtn,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->quitBtn,&QPushButton::clicked,this,&QWidget::close);

    //导航态点击返回：播放页恢复模态并置顶
    connect(ui->backBtn,&QPushButton::clicked,this,&MuzimiPlayer::backToPlayer);

    connect(ui->homePageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    connect(ui->myPageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    connect(ui->sysPageBtn,&pageSwitchButton::switchPage,this,&MuzimiPlayer::onSwitchPage);
    //我的页面点击上传视频后切换到上传视频页面
    connect(ui->myPage,&MyselfWidget::switchUploadVideoPage,this,[=](const QString& videoPath){
        onSwitchPage(UploadPage);
        ui->uploadVideo->setVideoTitle(videoPath);
    });
    //上传视频提交后切换回我的页面
    connect(ui->uploadVideo,&UploadVideoPage::switchMySelfPage,this,&MuzimiPlayer::onSwitchPage);
}

void MuzimiPlayer::resetSwitchButtonInfo(int pageId)
{
    QList<pageSwitchButton*> pageBtns = findChildren<pageSwitchButton*>();
    for(auto& pageBtn : pageBtns)
    {
        //上传页是"我的"的子页，导航高亮留在我的
        const int navPageId = (pageId == UploadPage) ? MyselfPage : pageId;
        pageBtn->setChecked(pageBtn->PageId() == navPageId);
        pageBtn->setTextColor(pageBtn->PageId() == navPageId ? "#3b4b38" : "#999999");
    }

    if(pageId == HomePage)
    {
        ui->homePageBtn->setIcon(":/images/homePage/homepage_checked.png");
        ui->myPageBtn->setIcon(":/images/homePage/mypage.png");
        ui->sysPageBtn->setIcon(":/images/homePage/syspage.png");
    }
    else if(pageId == MyselfPage)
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
        LOG() << "上传视频页面";
    }
}

void MuzimiPlayer::mousePressEvent(QMouseEvent *event)
{
    QPoint point = ui->head->mapFrom(this, event->position().toPoint());

    //判断按下位置是否在窗口head内,且按下的是左键时
    if(ui->head->rect().contains(point))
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

void MuzimiPlayer::_onSwitchPage(int pageId)
{
    ui->stackedWidget->setCurrentIndex(pageId);
    resetSwitchButtonInfo(pageId);
}

void MuzimiPlayer::switchToUserInfoPage(const QString &userId)
{
    //复用我的页面
    _onSwitchPage(MyselfPage);
    //加载其他用户个人信息
    ui->myPage->loadOtherUserInfo(userId);
}

void MuzimiPlayer::enterUserInfoFromPlayer(PlayerPage* player, const QString &userId)
{
    activePlayerPage = player;
    //播放页自行销毁（自己的关闭按钮）时同步退出导航态，避免 backBtn 成为僵尸按钮。
    //注意：Qt::UniqueConnection 不能配 lambda（运行时断言），必须用成员槽
    connect(player,&QObject::destroyed,this,
            &MuzimiPlayer::onPlayerDestroyed,Qt::UniqueConnection);

    //播放页保留实例，切非模态降层
    player->setNonModal();

    //复用我的页面加载该用户资料
    _onSwitchPage(MyselfPage);
    ui->myPage->loadOtherUserInfo(userId);

    //主窗口置顶
    ui->backBtn->show();
    show();
    raise();
    activateWindow();
}

void MuzimiPlayer::onPlayerDestroyed()
{
    //QPointer 在对象析构时已自动置空，这里再显式兜底并收掉返回按钮
    activePlayerPage = nullptr;
    ui->backBtn->hide();
}

void MuzimiPlayer::backToPlayer()
{
    activePlayerPage->setApplicationModal();
    activePlayerPage->raise();
    activePlayerPage->activateWindow();
    ui->backBtn->hide();
    _onSwitchPage(HomePage);
}

void MuzimiPlayer::closeEvent(QCloseEvent *event)
{
    //非模态导航期间关闭主窗口：把播放页一起关掉，杜绝孤儿窗口和后台空跑的 mpv；
    //播放页 closeEvent 会 deleteLater，QPointer 自动置空
    if(activePlayerPage != nullptr)
        activePlayerPage->close();
    event->accept();
}

void MuzimiPlayer::initShadowPatch()
{
    //投影只在启动时用 Qt 自己的投影算法渲染一张小图，之后按九宫格拉伸。
    //直接给 MuzimiPlayerBg 挂 QGraphicsDropShadowEffect 的话，窗口里任何一处重绘
    //都会把整棵子树重新渲染进离屏 pixmap 再模糊一遍，实测一帧要 7ms 以上。
    const int patchSize = 48,margin = 4;
    QWidget host;
    host.setAttribute(Qt::WA_DontShowOnScreen);
    host.setAttribute(Qt::WA_TranslucentBackground);
    host.resize(patchSize,patchSize);

    QWidget panel(&host);
    panel.setGeometry(margin,margin,patchSize-2*margin,patchSize-2*margin);
    panel.setStyleSheet("background-color:rgb(247,251,241);border-radius:12px;");

    QGraphicsDropShadowEffect* dropshadow = new QGraphicsDropShadowEffect(&panel);
    dropshadow->setColor(Qt::black);
    dropshadow->setOffset(0,0);
    dropshadow->setBlurRadius(5);
    panel.setGraphicsEffect(dropshadow);

    host.show();
    shadowPatch = host.grab().toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    //高分屏抓出来是物理像素，九宫格的切片宽度要按比例放大
    shadowPatchScale = qMax(1,qRound(shadowPatch.devicePixelRatio()));
    shadowPatch.setDevicePixelRatio(1);
}

void MuzimiPlayer::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    if(shadowPatch.isNull())
        return;

    //九宫格：角块 16px（外边距 4 + 圆角 12），四条直边取第 24 列/行拉伸
    const int corner = 16,mid = 24;
    const int slice = corner*shadowPatchScale;
    const int midSlice = mid*shadowPatchScale;
    const int size = shadowPatch.width();
    const QRect r = rect();
    QPainter painter(this);

    painter.drawImage(QRect(r.left(),r.top(),corner,corner),
                      shadowPatch,QRect(0,0,slice,slice));
    painter.drawImage(QRect(r.right()-corner+1,r.top(),corner,corner),
                      shadowPatch,QRect(size-slice,0,slice,slice));
    painter.drawImage(QRect(r.left(),r.bottom()-corner+1,corner,corner),
                      shadowPatch,QRect(0,size-slice,slice,slice));
    painter.drawImage(QRect(r.right()-corner+1,r.bottom()-corner+1,corner,corner),
                      shadowPatch,QRect(size-slice,size-slice,slice,slice));

    painter.drawImage(QRect(r.left()+corner,r.top(),r.width()-2*corner,corner),
                      shadowPatch,QRect(midSlice,0,1,slice));
    painter.drawImage(QRect(r.left()+corner,r.bottom()-corner+1,r.width()-2*corner,corner),
                      shadowPatch,QRect(midSlice,size-slice,1,slice));
    painter.drawImage(QRect(r.left(),r.top()+corner,corner,r.height()-2*corner),
                      shadowPatch,QRect(0,midSlice,slice,1));
    painter.drawImage(QRect(r.right()-corner+1,r.top()+corner,corner,r.height()-2*corner),
                      shadowPatch,QRect(size-slice,midSlice,slice,1));
}

void MuzimiPlayer::onSwitchPage(int pageId)
{
    _onSwitchPage(pageId);
    if(MyselfPage == pageId)
    {
        ui->myPage->loadMyselfInfo();
    }
    else if(pageId == HomePage)
    {
        ui->homePage->onRefreshBtnClicked();
    }
    else if(pageId == UploadPage)
    {
        ui->uploadVideo->resetPage();
    }
}

void MuzimiPlayer::mouseMoveEvent(QMouseEvent *event)
{
    QPoint point = ui->head->mapFrom(this, event->position().toPoint());

    if(ui->head->rect().contains(point))
    {
        if(event->buttons() & Qt::LeftButton)
        {
            move(event->globalPosition().toPoint()-dragPos);
            return;
        }
    }

}

