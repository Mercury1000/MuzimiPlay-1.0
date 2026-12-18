#include "muzimiplayer.h"
#include "ui_muzimiplayer.h"
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QPixmap>
#include <QPainter>
#include <QCloseEvent>
#include <QVariantAnimation>
#include <QGraphicsOpacityEffect>
#include <QSpacerItem>
#include "playerpage.h"
#include "homepagewidget.h"
#include "searchlineedit.h"
#include "model/datacenter.h"
#include "util.h"
#include "uimotion.h"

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
        offlineHint->setStyleSheet("background-color:rgba(247,251,241,235);color:#666666;font-size:20px;");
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
    ui->homePageBtn->setTextColor("#3B6939");
    ui->myPageBtn->setTextColor("#999999");
    ui->sysPageBtn->setTextColor("#999999");
    //导航胶囊样式由 pageSwitchButton 自身 :checked/:hover 管理（胶囊只包图标）

    //顶栏整合（B站客户端布局）：分类页签+搜索框上移到 logo 栏，标签行留在内容区首排
    if(auto* home = qobject_cast<HomePageWidget*>(ui->stackedWidget->widget(HomePage)))
    {
        QWidget* kinds = home->findChild<QWidget*>("classifys");
        QWidget* search = home->findChild<QWidget*>("search");
        QWidget* searchBox = home->findChild<QWidget*>("searchBox");
        if(kinds)
        {
            //顶 margin 6：28px 页签行落在 y28..56，与 logo 文字(title y28 h28)精确同线
            QWidget* kindWrap = new QWidget(this);
            auto* kl = new QHBoxLayout(kindWrap);
            kl->setContentsMargins(0,6,0,0);
            kl->addWidget(kinds);
            ui->horizontalLayout_3->insertWidget(1, kindWrap, 0, Qt::AlignVCenter);
        }
        if(search)
        {
            //搜索框包一层容器留右间距，插在弹簧后、窗口按钮前
            QWidget* wrap = new QWidget(this);
            auto* wl = new QHBoxLayout(wrap);
            wl->setContentsMargins(0,0,12,0);
            wl->addWidget(search);
            ui->horizontalLayout_4->insertWidget(1, wrap, 0, Qt::AlignVCenter);
        }
        if(searchBox)
            searchBox->hide();

        //搜索聚焦动效接线：分类渐隐收拢 + 搜索居中放大
        kindTabs = kinds;
        searchEdit = search;
        if(kindTabs && searchEdit)
        {
            kindsFade = new QGraphicsOpacityEffect(kindTabs);
            kindTabs->setGraphicsEffect(kindsFade);
            kindsAnim = new QVariantAnimation(this);
            kindsAnim->setDuration(160);
            kindsAnim->setEasingCurve(QEasingCurve::OutCubic);
            connect(kindsAnim,&QVariantAnimation::valueChanged,this,[this](const QVariant& v){
                kindsT = v.toDouble();
                kindTabs->setMaximumWidth(kindsT >= 1.0 ? 16777215 : qRound(kindsBaseWidth*kindsT));
                kindsFade->setOpacity(kindsT);
                syncSearchCenter();
            });
            searchAnim = new QVariantAnimation(this);
            searchAnim->setDuration(180);
            searchAnim->setEasingCurve(QEasingCurve::OutCubic);
            connect(searchAnim,&QVariantAnimation::valueChanged,this,[this](const QVariant& v){
                searchT = v.toDouble();
                //只增宽不改高：圆角恒为高/2，放大过程边框始终完整胶囊
                searchEdit->setFixedSize(qRound(320+200*searchT), 36);
                syncSearchCenter();
            });
            //缩回完成后撤居中弹簧、渐隐回分类；过程中尺寸与位置同帧联动
            connect(searchAnim,&QVariantAnimation::finished,this,[this]{
                if(searchExpanded)
                    return;
                if(centerSpacer)
                {
                    ui->horizontalLayout_4->removeItem(centerSpacer);
                    delete centerSpacer;
                    centerSpacer = nullptr;
                    ui->horizontalLayout_4->invalidate();
                }
                kindsAnim->stop();
                kindsAnim->setStartValue(kindsT);
                kindsAnim->setEndValue(1.0);
                kindsAnim->start();
            });
            searchEdit->installEventFilter(this);
        }
    }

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

    //返回按钮只在播放页头像跳转的导航态、或首页搜索结果列表出现，默认隐藏
    ui->backBtn->raise();
    updateBackBtnVisible();
}

void MuzimiPlayer::connectSignalAndSlot()
{
    connect(ui->minBtn,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->quitBtn,&QPushButton::clicked,this,&QWidget::close);

    //导航态点击返回：播放页恢复模态并置顶
    connect(ui->backBtn,&QPushButton::clicked,this,&MuzimiPlayer::onBackBtnClicked);
    //首页进入/离开搜索结果列表：决定返回按钮是否出现
    connect(ui->homePage,&HomePageWidget::searchStateChanged,this,&MuzimiPlayer::onSearchStateChanged);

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

bool MuzimiPlayer::eventFilter(QObject *watched, QEvent *event)
{
    if(watched == searchEdit)
    {
        if(event->type() == QEvent::FocusIn)
            expandSearch();
        else if(event->type() == QEvent::FocusOut)
            collapseSearch();
    }
    return QWidget::eventFilter(watched, event);
}

void MuzimiPlayer::expandSearch()
{
    if(searchExpanded || !kindTabs || !searchEdit)
        return;
    searchExpanded = true;
    kindsBaseWidth = kindTabs->isVisible() ? kindTabs->width() : 0;
    expandFree0 = ui->horizontalLayout_4->itemAt(0)->geometry().width();
    //居中弹簧：宽度由 syncSearchCenter 随动画进度实时驱动
    if(!centerSpacer)
    {
        centerSpacer = new QSpacerItem(0,0,QSizePolicy::Fixed,QSizePolicy::Minimum);
        ui->horizontalLayout_4->insertSpacerItem(2, centerSpacer);
    }
    //分类渐隐 + 宽度收拢
    kindsAnim->stop();
    kindsAnim->setStartValue(kindsT);
    kindsAnim->setEndValue(0.0);
    kindsAnim->start();
    //搜索轻快放大
    searchAnim->stop();
    searchAnim->setStartValue(searchT);
    searchAnim->setEndValue(1.0);
    searchAnim->start();
}

void MuzimiPlayer::collapseSearch()
{
    if(!searchExpanded)
        return;
    searchExpanded = false;
    //尺寸与位置同帧回退：弹簧宽度随进度收零，不再"先还原形状再跳回原位"
    searchAnim->stop();
    searchAnim->setStartValue(searchT);
    searchAnim->setEndValue(0.0);
    searchAnim->start();
}

void MuzimiPlayer::syncSearchCenter()
{
    if(!centerSpacer)
        return;
    //可用自由空间 = 初始自由 + 分类让出的(仅首页可见时) + 搜索增宽占掉的
    const double kindsRelease = kindTabs->isVisible() ? kindsBaseWidth*(1.0-kindsT) : 0.0;
    const double free = expandFree0 + kindsRelease - 200.0*searchT;
    const double c = qMax(0.0, free*0.5*searchT);
    centerSpacer->changeSize(qRound(c),0,QSizePolicy::Fixed,QSizePolicy::Minimum);
    ui->horizontalLayout_4->invalidate();
}

void MuzimiPlayer::resetSwitchButtonInfo(int pageId)
{
    QList<pageSwitchButton*> pageBtns = findChildren<pageSwitchButton*>();
    for(auto& pageBtn : pageBtns)
    {
        //上传页是"我的"的子页，导航高亮留在我的
        const int navPageId = (pageId == UploadPage) ? MyselfPage : pageId;
        pageBtn->setChecked(pageBtn->PageId() == navPageId);
        pageBtn->setTextColor(pageBtn->PageId() == navPageId ? "#3B6939" : "#999999");
    }
    //顶栏分类页签只在首页显示
    if(kindTabs)
        kindTabs->setVisible(pageId == HomePage);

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
    //页面切走了，搜索态返回按钮要跟着收起/恢复
    updateBackBtnVisible();
    UiMotion::fadeIn(ui->stackedWidget->currentWidget());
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
    playerNavActive = true;
    updateBackBtnVisible();
    show();
    raise();
    activateWindow();
}

void MuzimiPlayer::onPlayerDestroyed()
{
    //QPointer 在对象析构时已自动置空，这里再显式兜底并收掉返回按钮
    activePlayerPage = nullptr;
    playerNavActive = false;
    updateBackBtnVisible();
}

void MuzimiPlayer::backToPlayer()
{
    if(activePlayerPage == nullptr)
        return;
    activePlayerPage->setApplicationModal();
    activePlayerPage->raise();
    activePlayerPage->activateWindow();
    playerNavActive = false;
    _onSwitchPage(HomePage);
    updateBackBtnVisible();
}

void MuzimiPlayer::updateBackBtnVisible()
{
    //播放页导航态优先；否则只有停在首页搜索结果列表时才显示
    const bool visible = playerNavActive
                         || (homeInSearch && ui->stackedWidget->currentIndex() == HomePage);
    ui->backBtn->setVisible(visible);
}

void MuzimiPlayer::onBackBtnClicked()
{
    if(playerNavActive)
    {
        backToPlayer();
        return;
    }
    //搜索态：退出搜索回到首页全部视频
    if(homeInSearch)
        ui->homePage->exitSearch();
}

void MuzimiPlayer::onSearchStateChanged(bool inSearch)
{
    homeInSearch = inSearch;
    updateBackBtnVisible();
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

