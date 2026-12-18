#include "playerpage.h"
#include "ui_playerpage.h"
#include <QEvent>
#include <QCursor>
#include <QIcon>
#include <QVariantAnimation>
#include "toast.h"
#include "bulletscreenitem.h"
#include <QShortcut>
#include "util.h"
#include "model/datacenter.h"
#include "muzimiplayer.h"

QPointer<PlayerPage> PlayerPage::activePage = nullptr;

PlayerPage::PlayerPage(const model::VideoInfo &videoInfo,QWidget *parent)
    : QWidget(parent)
    , videoInfo(videoInfo)
    , durationSec(videoInfo.videoDuration/1000.0)
    , ui(new Ui::PlayerPage)
{
    //旧页在 closeEvent 里 deleteLater，不会和新页共存
    if(activePage)
        activePage->onQuitBtnClicked();
    activePage = this;

    login = new Login();

    ui->setupUi(this);
    updateVideoInfoUI();
    volume = new Volumn(this);
    playSpeed = new PlaySpeed(this);
    mpvPlayer = new MpvPlayer(ui->screen);
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowModal);
    onSetVolume(volume->getVolume());

    //恢复上次缓存的画面方向和播放进度
    {
        model::PlayRecord record;
        if(model::DataCenter::getInstance()->getPlayRecord(videoInfo.videoId, record))
        {
            rotateDeg = record.rotateDeg;
            //离片尾太近就当已经播完，下次从头播
            if(record.pos > 1.0 && durationSec > 0 && record.pos < durationSec - 3.0)
            {
                pendingRestorePos = record.pos;
                restorePending = true;
            }
        }
        if(rotateDeg != 0)
            mpvPlayer->setVideoRotate(rotateDeg);
    }

    //鼠标移入音量/倍速按钮时弹出对应弹窗
    ui->volumeBtn->installEventFilter(this);
    ui->speedBtn->installEventFilter(this);
    //延时关闭弹窗：鼠标离开按钮和弹窗后再隐藏，移动到弹窗途中不会闪退
    popupHideTimer = new QTimer(this);
    popupHideTimer->setInterval(250);
    //沉浸模式：播放中无鼠标活动 2.5s 后收起上下黑边，画面铺满窗口
    chromeTimer = new QTimer(this);
    chromeTimer->setSingleShot(true);
    chromeTimer->setInterval(2500);
    chromeAnim = new QVariantAnimation(this);
    chromeAnim->setDuration(220);
    chromeAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(chromeAnim,&QVariantAnimation::valueChanged,this,[this](const QVariant& v){
        setChromeProgress(v.toDouble());
    });
    //画面区也要感知无按键鼠标移动，否则藏在黑边外的活动检测不到
    setMouseTracking(true);
    ui->screen->setMouseTracking(true);
    ui->screen->installEventFilter(this);
    //平滑播放时钟：进度条和弹幕都按它刷新，不再各自等 mpv 的整秒回调
    playClock = new QTimer(this);
    playClock->setTimerType(Qt::PreciseTimer);
    playClock->setInterval(8);
    sinceTick.start();
    playClock->start();
    //弹幕开关：默认开启，checked 表示弹幕开启
    ui->bulletScreenBtn->setCheckable(true);
    ui->bulletScreenBtn->setChecked(true);
    //播放按钮绑定快捷键空格
    QShortcut* shortcut = new QShortcut(ui->playBtn);
    shortcut->setKey(Qt::Key_Space);
    //设置快捷键行为：模拟播放按钮点击
    connect(shortcut,&QShortcut::activated,this,[this]{ui->playBtn->animateClick();});

    initBulletScreenArea();

    if(model::VideoStatus::waitForChecking==videoInfo.videoStatus
        || model::VideoStatus::discard==videoInfo.videoStatus
        || model::VideoStatus::reject==videoInfo.videoStatus)
    {
        onBulletScreenBtnToggled(false);
        ui->bulletScreenBtn->setEnabled(false);
        ui->likeImageBtn->setEnabled(false);
    }
    loadingSpinner = new LoadingSpinner(this);
    //帧迟迟不就绪才显示转圈，正常 seek 一闪而过就不用转
    spinnerDelay = new QTimer(this);
    spinnerDelay->setSingleShot(true);
    spinnerDelay->setInterval(2000);
    connectSignalAndSlots();
    //检测视频是否已点赞
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->getIsLikeVideoAsync(videoInfo.videoId);
    likeCount = videoInfo.likeCount;
}

PlayerPage::~PlayerPage()
{
    //先关 mpv 再拆界面：mpv 的渲染窗口就是 ui->screen，窗口先没了它还在往上画会崩
    delete mpvPlayer;
    delete login;
    delete ui;
}

void PlayerPage::mousePressEvent(QMouseEvent *event)
{
    noteChromeActivity();
    QPoint point = event->position().toPoint();
    if(ui->playHead->geometry().contains(point))
    {
        if(event->button()==Qt::LeftButton)
        {
            dragPos = event->globalPosition().toPoint() - this->geometry().topLeft();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

bool PlayerPage::eventFilter(QObject *watched, QEvent *event)
{
    //画面区的鼠标移动/点击也算活动：藏着就展开黑边，展开着就重置倒计时
    if(watched == ui->screen &&
        (event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress))
    {
        noteChromeActivity();
    }
    //双击画面切换全屏（B站播放器惯例），再双击还原
    if(watched == ui->screen && event->type() == QEvent::MouseButtonDblClick)
    {
        if(isFullScreen())
            showNormal();
        else
            showFullScreen();
        return true;
    }
    //鼠标移入按钮即弹出窗口，并开始检测鼠标是否还在按钮/弹窗范围内
    if(event->type() == QEvent::Enter)
    {
        if(watched == ui->volumeBtn)
        {
            positionVolumePopup();
            volume->show();
            popupHideTimer->start();
        }
        else if(watched == ui->speedBtn)
        {
            positionSpeedPopup();
            playSpeed->show();
            popupHideTimer->start();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void PlayerPage::startPlaying()
{
    loadBulletScreenData();

    playPos = 0;
    sinceTick.restart();
    lastPublishedPos = -1;
    lastSpawnTime = -1;
    playtime = 0;
    ended = false;
    scrubbing = false;
    seeking = false;
    loading = true;
    updateLoadingSpinner();
    ui->videoDuration->setText(secondToTime(0)+"/"+secondToTime(qRound64(durationSec)));
    clearBulletScreenItems();

    isUpdatePlayNum = false;

    //起播/重载期间黑边保持可见，首帧就绪后再开始隐藏倒计时
    showChrome();
    chromeTimer->stop();

    //构造m3u8文件的url，然后交给m3u8播放
    auto dataCenter = model::DataCenter::getInstance();
    QString m3u8FileUrl = dataCenter->getServerUrl()+"/HttpService/downloadVideo?fileId=" + videoInfo.videoFileId;
    mpvPlayer->startPlay(m3u8FileUrl);
    //视频加载成功后默认会自动播放，先设置为暂停由用户选择播放
    mpvPlayer->pause();
}

void PlayerPage::setUserAvatar(const QByteArray &imageData)
{
    int side = ui->userAvatar->width();
    ui->userAvatar->setIconSize(QSize(side,side));
    ui->userAvatar->setIcon(makeRoundIcon(imageData,side/2));
}

void PlayerPage::setNonModal()
{
    //文档保证：窗口可见时改 modality 不生效，必须先 hide 再 show
    hide();
    setWindowModality(Qt::NonModal);
    setAttribute(Qt::WA_ShowModal, false);
    show();
}

void PlayerPage::setApplicationModal()
{
    hide();
    setWindowModality(Qt::ApplicationModal);
    setAttribute(Qt::WA_ShowModal, true);
    show();
}

void PlayerPage::setPlayPage(const QString &whichPage)
{
    this->whichPage = whichPage;
}

void PlayerPage::positionVolumePopup()
{
    //弹窗水平居中于音量按钮，底部贴在按钮上方 8px，任何窗口尺寸下都自动对齐
    QPoint center = ui->volumeBtn->mapToGlobal(ui->volumeBtn->rect().center());
    QPoint top = ui->volumeBtn->mapToGlobal(QPoint(0, 0));
    volume->move(center.x() - volume->width()/2, top.y() - volume->height() - 8);
}

void PlayerPage::positionSpeedPopup()
{
    QPoint center = ui->speedBtn->mapToGlobal(ui->speedBtn->rect().center());
    QPoint top = ui->speedBtn->mapToGlobal(QPoint(0, 0));
    playSpeed->move(center.x() - playSpeed->width()/2, top.y() - playSpeed->height() - 8);
}

void PlayerPage::onPopupHideCheck()
{
    QPoint cursor = QCursor::pos();
    //判断鼠标是否悬停在某个控件（顶层弹窗也用全局坐标）上
    auto hit = [cursor](const QWidget* w){
        return QRect(w->mapToGlobal(QPoint(0, 0)), w->size()).contains(cursor);
    };

    if(volume->isVisible() && !hit(volume) && !hit(ui->volumeBtn))
        volume->hide();
    if(playSpeed->isVisible() && !hit(playSpeed) && !hit(ui->speedBtn))
        playSpeed->hide();

    //两个弹窗都隐藏后停止检测
    if(!volume->isVisible() && !playSpeed->isVisible())
        popupHideTimer->stop();
}

void PlayerPage::onLikeBtnClicked()
{
    if(whichPage == "systemPage")
    {
        Toast::showMessage("管理员审核视频时无需对视频点赞");
        return;
    }

    auto dataCenter = model::DataCenter::getInstance();
    if(dataCenter->getMyselfInfo()->isTempUser())
    {
        Toast::showMessage("请先登录,登录完成后才能进行点赞操作",login);
        return;
    }

    likeClicked = true;
    isLike = !isLike;
    //更新点赞图标
    if(isLike){
        likeCount++;
        ui->likeImageBtn->setStyleSheet("background-image : url(:/images/PlayPage/cancelLike.png);"
                                        "background-repeat : no-repeat;"
                                        "background-position : center;");
    }
    else{
        if(likeCount > 0)
            likeCount--;
        ui->likeImageBtn->setStyleSheet("background-image : url(:/images/PlayPage/like.png);"
                                        "background-repeat : no-repeat;"
                                        "background-position : center;");
    }
    //更新点赞数量
    ui->likeNum->setText(intToString(likeCount));
}

void PlayerPage::onQuitBtnClicked()
{
    if(videoInfo.likeCount != likeCount)
    {
        //同步服务器
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->setLikeNumberAsync(videoInfo.videoId);

        //更新缓存视频列表的点赞信息
        auto videoListPtr = dataCenter->getVideoListPtr();
        videoListPtr->updataLikeNum(videoInfo.videoId,likeCount);

        auto userVideoList = dataCenter->getUserVideoListPtr();
        if(!userVideoList->videoInfos.isEmpty())
            userVideoList->updataLikeNum(videoInfo.videoId,likeCount);

        auto checkVideoList = dataCenter->getCheckVideoListPtr();
        if(!checkVideoList->videoInfos.isEmpty())
            checkVideoList->updataLikeNum(videoInfo.videoId,likeCount);

        //通知videoBox进行更新
        emit updateVideoBoxLikeNum(likeCount);
    }
    //关页前把进度和旋转角度记下来
    savePlayRecord();
    close();
}

void PlayerPage::savePlayRecord()
{
    if(videoInfo.videoId.isEmpty())
        return;
    //缓存位置还没恢复完就关页（例如刚开就关）：不能把 0 写回去覆盖旧记录
    if(restorePending)
        return;
    //播完的视频下次从头播，不留进度
    double pos = ended ? 0 : currentPlayPos();
    model::DataCenter::getInstance()->setPlayRecord(videoInfo.videoId, pos, rotateDeg);
}

void PlayerPage::onRotateLeftBtnClicked()
{
    //向左（逆时针）转 90°，角度保持在 0/90/180/270
    rotateDeg = (rotateDeg + 270) % 360;
    mpvPlayer->setVideoRotate(rotateDeg);
    savePlayRecord();
}

void PlayerPage::onRotateRightBtnClicked()
{
    //向右（顺时针）转 90°
    rotateDeg = (rotateDeg + 90) % 360;
    mpvPlayer->setVideoRotate(rotateDeg);
    savePlayRecord();
}

void PlayerPage::onPlaySpeedChanged(double speed)
{
    //倍速不只是交给 mpv，本地外推时钟也要跟着变，否则进度条和弹幕会走错速度
    speedRate = speed;
    mpvPlayer->setPlaySpeed(speed);
}

void PlayerPage::onSetVolume(int v)
{
    mpvPlayer->setVolume(v);
}

void PlayerPage::onPlayPositonChanged(double pos)
{
    if(ended)
        return;

    //seek 期间丢弃旧位置的锚点
    if(seeking && qAbs(pos - playPos) > 1.0)
        return;

    if(!qFuzzyCompare(pos, playPos))
    {
        if(qAbs(pos - playPos) > 1.5)
            lastSpawnTime = pos - 1.0;
        playPos = pos;
        sinceTick.restart();
    }

    int64_t seconds = (int64_t)pos;
    //只在整秒变化时刷；拖动中由 sliderMoved 接管
    if(!scrubbing && seconds != playtime)
    {
        playtime = seconds;
        ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(qRound64(durationSec)));
    }
}

void PlayerPage::onPlayEnded()
{
    if(ended)
        return;

    ended = true;
    isPlaying = false;
    playPos = durationSec;
    lastPublishedPos = -1;
    playtime = qRound64(durationSec);
    ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(qRound64(durationSec)));
    ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));

    //seek 到片尾时 mpv 发的是 EOF 不是 PLAYBACK_RESTART
    seeking = false;
    loading = false;
    updateLoadingSpinner();
    //画面保留最后一帧，屏上残留的弹幕要收掉
    clearBulletScreenItems();
    //播完即清掉缓存进度（ended 状态下 savePlayRecord 记 0），下次从头播
    savePlayRecord();
    //播完回到常驻界面
    showChrome();
}

double PlayerPage::currentPlayPos() const
{
    //暂停或 seek 期间不推进
    if(!isPlaying || seeking)
        return playPos;

    double pos = playPos + sinceTick.elapsed()/1000.0*speedRate;
    //mpv 在结尾可能不再发新锚点，别让外推跑过片长
    return pos > durationSec ? durationSec : pos;
}

void PlayerPage::onPlayClockTick()
{
    double pos = currentPlayPos();

    if(isPlaying && lastPublishedPos >= 0 && pos < lastPublishedPos
        && lastPublishedPos - pos < 1.5)
        pos = lastPublishedPos;

    //暂停时位置不变，不必每帧重画进度条和弹幕
    if(qFuzzyCompare(pos, lastPublishedPos))
        return;

    lastPublishedPos = pos;
    //拖动中进度条由鼠标决定，弹幕仍按实际播放位置走
    if(!scrubbing && durationSec > 0)
        ui->videoSlider->setPlayStep(pos/durationSec);
    //投放本帧新跨过的整秒
    showBulletScreen(pos);

    //弹幕位置只由播放位置决定
    for(QWidget* track : {top, middle, bottom})
        for(BulletScreenItem* item : track->findChildren<BulletScreenItem*>())
            item->updatePosition(pos);
}

void PlayerPage::onSetPlayProgress(double playRatio)
{
    scrubbing = false;
    if(durationSec <= 0)
        return;

    double seconds = durationSec*playRatio;
    if(ended && seconds<durationSec)
    {
        ended=false;
        isPlaying=true;
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/stop.png"));
        startPlaying();
        mpvPlayer->play();
    }
    //先挪本地时钟，别等 mpv 回声
    playPos = seconds;
    sinceTick.restart();
    lastPublishedPos = -1;
    playtime = qRound64(seconds);
    ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(qRound64(durationSec)));
    //不补历史弹幕，只投落点这一秒
    lastSpawnTime = seconds - 1.0;
    clearBulletScreenItems();
    //只锁播放中的 seek
    seeking = isPlaying;
    updateLoadingSpinner();
    mpvPlayer->setCurrentTimePos(seconds);
    //拖动结束，播放中恢复隐藏倒计时
    if(isPlaying)
        chromeTimer->start();
    //拖到的新位置也要记下来
    savePlayRecord();
}

void PlayerPage::onSliderPressed()
{
    scrubbing = true;
    //拖动进度条期间黑边常驻
    showChrome();
}

void PlayerPage::onSliderMoved(double playRatio)
{
    if(durationSec <= 0)
        return;

    //拖动中只预览时间，不 seek；释放再触发
    int64_t preview = qRound64(durationSec*playRatio);
    ui->videoDuration->setText(secondToTime(preview)+"/"+secondToTime(qRound64(durationSec)));
}

void PlayerPage::onSeekFinished()
{
    if(!seeking && !loading)
        return;

    //起播首帧就绪：把上次缓存的位置接上（只恢复一次，重播不再恢复）
    if(restorePending)
    {
        restorePending = false;
        double pos = pendingRestorePos;
        pendingRestorePos = 0;
        playPos = pos;
        sinceTick.restart();
        lastPublishedPos = -1;
        playtime = qRound64(pos);
        //不补历史弹幕，只投落点这一秒
        lastSpawnTime = pos - 1.0;
        ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(qRound64(durationSec)));
        if(durationSec > 0)
            ui->videoSlider->setPlayStep(pos/durationSec);
        clearBulletScreenItems();
        mpvPlayer->setCurrentTimePos(pos);
    }

    seeking = false;
    loading = false;
    //以第一帧就绪为新锚点
    sinceTick.restart();
    updateLoadingSpinner();
    //首帧就绪，恢复隐藏倒计时
    if(isPlaying && !scrubbing)
        chromeTimer->start();
}

void PlayerPage::onLoadFailed()
{
    //文件打不开：结束"等待首帧"，不能让转圈一直转
    loading = false;
    seeking = false;
    //加载失败就不再恢复缓存位置，否则下次起播会跳到一个没验证过的点
    restorePending = false;
    pendingRestorePos = 0;
    isPlaying = false;
    //置成播完态，再点播放会走 startPlaying 重新加载，相当于重试
    ended = true;
    ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));
    updateLoadingSpinner();
    Toast::showMessage("视频加载失败");
    //加载失败回到常驻界面
    showChrome();
}

void PlayerPage::onBulletScreenBtnToggled(bool opened)
{
    isStartBs = opened;
    ui->bulletScreenText->setEnabled(opened);
    ui->bulletScreenText->setPlaceholderText(opened ? "请输入文本..." : "已关闭弹幕");
    if(opened)
    {
        bulletScreens->show();
    }
    else
    {
        bulletScreens->hide();
    }
}

void PlayerPage::onSendBulletScreenBtnClicked(const QString &text)
{
    if(whichPage == "systemPage")
    {
        Toast::showMessage("视频审核中禁止发送弹幕!!!");
        return;
    }

    if(text.isEmpty())
    {
        Toast::showMessage("请先输入弹幕内容");
        return;
    }

    //用户登录之后才能发送弹幕
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->isTempUser())
    {
        Toast::showMessage("请先登录，登录后才能发送弹幕",login);
        return;
    }

    double now = currentPlayPos();
    double pxPerSec = (top->width()+30*18)/(double)(bulletScreenDuration/1000.0);
    const int need = 4*18;

    BulletScreenItem* bsItem = new BulletScreenItem(this);
    bsItem->setBulletScreenText(text);
    bsItem->showBorder();
    bsItem->adjustSize();

    //挑最早能让出右侧空档的轨道；三条都占着就按标称速度排队
    QWidget* track = top;
    double startTime = now;
    bool first = true;
    for(QWidget* t : {top, middle, bottom})
    {
        double freeAt = now;
        for(BulletScreenItem* item : t->findChildren<BulletScreenItem*>())
            freeAt = qMax(freeAt, item->clearanceTime(need));
        if(first || freeAt < startTime)
        {
            first = false;
            track = t;
            startTime = freeAt;
        }
    }

    bsItem->setParent(track);
    bsItem->setBulletScreenAniMation(startTime, (track->width() + bsItem->width())/pxPerSec);
    bsItem->updatePosition(now);
    ui->bulletScreenText->setText("");

    //把弹幕数据发送给服务器
    model::BarrageInfo barrageInfo;
    barrageInfo.text = text;
    barrageInfo.playTime = qRound64(now);
    barrageInfo.userId = myselfInfo->userId;

    dataCenter->uploadBarrageAsync(videoInfo.videoId,barrageInfo);

    //将发送的弹幕在本地缓存一份
    auto& barrageDatas = dataCenter->getBarrageData();
    barrageDatas[barrageInfo.playTime].push_back(barrageInfo);
}

void PlayerPage::onGetIsLikeVideoDone(const QString &videoId, bool isLike)
{
    if(likeClicked || videoId != videoInfo.videoId)
        return;
    if(isLike){
        ui->likeImageBtn->setStyleSheet("background-image : url(:/images/PlayPage/cancelLike.png);"
                                        "background-repeat : no-repeat;"
                                        "background-position : center;");
    }else{
        ui->likeImageBtn->setStyleSheet("background-image : url(:/images/PlayPage/like.png);"
                                        "background-repeat : no-repeat;"
                                        "background-position : center;");
    }
    this->isLike = isLike;
}

void PlayerPage::onAvatarBtnClicked()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo != nullptr && myselfInfo->isTempUser())
    {
        Toast::showMessage("请先登录或注册!!!");
        QTimer::singleShot(2000,this,[=]{
            //播放页保留实例，只切非模态并降层，不能再走 onQuitBtnClicked/close
            auto muzimiPlayer = MuzimiPlayer::getInstance();
            muzimiPlayer->enterUserInfoFromPlayer(this, videoInfo.userId);
        });
        return;
    }

    //播放页保留实例，只切非模态并降层，不能再走 onQuitBtnClicked/close
    auto muzimiPlayer = MuzimiPlayer::getInstance();
    muzimiPlayer->enterUserInfoFromPlayer(this, videoInfo.userId);
}

void PlayerPage::connectSignalAndSlots()
{
    auto dataCenter = model::DataCenter::getInstance();
    //鼠标离开按钮和弹窗后延时收起
    connect(popupHideTimer,&QTimer::timeout,this,&PlayerPage::onPopupHideCheck);
    //沉浸模式：无活动超时收起黑边
    connect(chromeTimer,&QTimer::timeout,this,&PlayerPage::onChromeHideTimeout);
    //8ms 播放时钟：进度条和弹幕都靠它刷新
    connect(playClock,&QTimer::timeout,this,&PlayerPage::onPlayClockTick);
    //最小化
    connect(ui->minBtn,&QPushButton::clicked,this,&QWidget::showMinimized);
    //画面向左/向右旋转 90°
    connect(ui->rotateLeftBtn,&QPushButton::clicked,this,&PlayerPage::onRotateLeftBtnClicked);
    connect(ui->rotateRightBtn,&QPushButton::clicked,this,&PlayerPage::onRotateRightBtnClicked);
    //最大化/还原
    connect(ui->maxBtn,&QPushButton::clicked,this,[this]{ if(isMaximized()){ showNormal();}else{ showMaximized();}});
    //关闭播放页并检测点赞状态是否改变
    connect(ui->quitBtn,&QPushButton::clicked,this,&PlayerPage::onQuitBtnClicked);
    //播放/暂停
    connect(ui->playBtn,&QPushButton::clicked,this,&PlayerPage::onPlayBtnClicked);
    //静音切换
    connect(ui->volumeBtn,&QPushButton::clicked,this,&PlayerPage::onVolumeBtnClicked);
    //头像点击显示作者页面
    connect(ui->userAvatar,&QPushButton::clicked,this,&PlayerPage::onAvatarBtnClicked);
    //音量弹窗拖动音量
    connect(volume,&Volumn::volumeChanged,this,&PlayerPage::onSetVolume);
    //弹幕开关
    connect(ui->bulletScreenBtn,&QPushButton::toggled,this,&PlayerPage::onBulletScreenBtnToggled);
    //发送弹幕
    connect(ui->bulletScreenText,&BarrageEdit::sendBulletScreen,this,&PlayerPage::onSendBulletScreenBtnClicked);
    //点赞
    connect(ui->likeImageBtn,&QPushButton::clicked,this,&PlayerPage::onLikeBtnClicked);
    //倍速弹窗选择倍速
    connect(playSpeed,&PlaySpeed::setPlaySpeed,this,&PlayerPage::onPlaySpeedChanged);
    //mpv 播放位置锚点
    connect(mpvPlayer,&MpvPlayer::playPositionChanged,this,&PlayerPage::onPlayPositonChanged);
    //正常播到片尾
    connect(mpvPlayer,&MpvPlayer::playEnded,this,&PlayerPage::onPlayEnded);
    //seek/起播首帧就绪，结束转圈
    connect(mpvPlayer,&MpvPlayer::seekFinished,this,&PlayerPage::onSeekFinished);
    //文件打不开：结束转圈并提示
    connect(mpvPlayer,&MpvPlayer::loadFailed,this,&PlayerPage::onLoadFailed);
    //拖动结束提交 seek
    connect(ui->videoSlider,&playSlider::setPlayProgress,this,&PlayerPage::onSetPlayProgress);
    //开始拖动进度条
    connect(ui->videoSlider,&playSlider::sliderPressed,this,&PlayerPage::onSliderPressed);
    //拖动中预览时间
    connect(ui->videoSlider,&playSlider::sliderMoved,this,&PlayerPage::onSliderMoved);
    //设置视频点赞状态
    connect(dataCenter,&model::DataCenter::getIsLikeVideoDone,this,&PlayerPage::onGetIsLikeVideoDone);
    //只接收当前视频的弹幕响应，避免其他视频的迟到响应污染本地弹幕
    connect(dataCenter,&model::DataCenter::getVideoBarrageDone,this,
            [this](const QString& videoId,bool isSuccess){
        if(videoId != videoInfo.videoId)
            return;
        if(isSuccess)
            barrages = model::DataCenter::getInstance()->getBarrageData();
        else
            barrages.clear();
    });
    //2秒还没有首帧才显示转圈
    connect(spinnerDelay,&QTimer::timeout,this,[this]{if(!seeking && !loading){return;}  positionLoadingSpinner();  loadingSpinner->start();});
}

void PlayerPage::onPlayBtnClicked()
{
    if(!isPlaying)
    {
        //从暂停恢复：以冻结位置为锚点重新起算，别把暂停这段时间也算进外推
        isPlaying = true;
        sinceTick.restart();
        if(ended)
        {
            startPlaying();
        }
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/stop.png"));
        mpvPlayer->play();
    }
    else
    {
        //暂停：先把外推值固化进锚点，否则进度条会回弹到 mpv 上一个锚点
        playPos = currentPlayPos();
        isPlaying = false;
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));
        mpvPlayer->pause();
        //暂停时顺手记一次进度，异常退出也能恢复到最近位置
        savePlayRecord();
    }
    if(!isUpdatePlayNum)
    {
        updatePlayNum();
        isUpdatePlayNum = true;
    }
    //播放中开始隐藏倒计时；暂停时黑边常驻
    if(isPlaying)
        chromeTimer->start();
    else
        showChrome();
}

void PlayerPage::onVolumeBtnClicked()
{
    isMuted = !isMuted;
    mpvPlayer->setMute(isMuted);
    updateVolumeBtnIcon();
}

void PlayerPage::updateVolumeBtnIcon()
{
    QString icon = isMuted ? "volume_closed.png" : "volumn.png";
    ui->volumeBtn->setIcon(QIcon(":/images/PlayPage/" + icon));
}

void PlayerPage::initBulletScreenArea()
{
    bulletScreens = new QDialog(this);
    bulletScreens->setWindowFlags(Qt::FramelessWindowHint|Qt::Dialog);
    bulletScreens->setAttribute(Qt::WA_TranslucentBackground);

    //添加垂直布局器
    QVBoxLayout* layout = new QVBoxLayout(bulletScreens);
    bulletScreens->setLayout(layout);
    //添加显示三行弹幕的控件
    top = new QFrame(this);
    middle = new QFrame(this);
    bottom = new QFrame(this);

    layout->addWidget(top);
    layout->addWidget(middle);
    layout->addWidget(bottom);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);

    //尺寸和位置全部交给 positionBulletScreenArea，这里不 show：
    //构造期窗口还没摆放，此时 show 会先在错误位置闪一下
    positionBulletScreenArea();
}

void PlayerPage::positionBulletScreenArea()
{
    if(bulletScreens == nullptr) return;

    int w = ui->screen->width();
    top->setFixedSize(w,38);
    middle->setFixedSize(w,38);
    bottom->setFixedSize(w,38);
    bulletScreens->setMinimumSize(w,38*3);
    bulletScreens->resize(w,38*3);
    bulletScreens->move(ui->screen->mapToGlobal(QPoint(0,0)));
}

void PlayerPage::positionLoadingSpinner()
{
    if(loadingSpinner == nullptr)
        return;
    QPoint center = ui->screen->mapToGlobal(ui->screen->rect().center());
    loadingSpinner->move(center.x()-loadingSpinner->width()/2,
                         center.y()-loadingSpinner->height()/2);
}

void PlayerPage::updateLoadingSpinner()
{
    if(loadingSpinner == nullptr)
        return;

    if((seeking || loading) && isVisible())
    {
        if(!loadingSpinner->isVisible() && !spinnerDelay->isActive())
            spinnerDelay->start();
    }
    else
    {
        spinnerDelay->stop();
        loadingSpinner->stop();
    }
}

void PlayerPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    //摆放完成后才让弹幕窗口露面，之后靠 move/resize 事件跟随
    positionBulletScreenArea();
    positionLoadingSpinner();
    if(isStartBs) bulletScreens->show();
    updateLoadingSpinner();
    //窗口（重新）显示时，播放中恢复隐藏倒计时
    if(isPlaying && !scrubbing)
        chromeTimer->start();
}

void PlayerPage::closeEvent(QCloseEvent *event)
{
    //关页前落盘播放记录：进度 + 旋转角度
    savePlayRecord();
    model::DataCenter::getInstance()->saveDataFile();
    //关闭即销毁：播放页不回收，留着就是后台一个还在跑的 mpv 实例
    QWidget::closeEvent(event);
    deleteLater();
}

void PlayerPage::moveEvent(QMoveEvent *event)
{
    QWidget::moveEvent(event);
    positionBulletScreenArea();
    positionLoadingSpinner();
}

void PlayerPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionBulletScreenArea();
    positionLoadingSpinner();
}

void PlayerPage::loadBulletScreenData()
{
    //从服务器获取弹幕数据
    auto dataCenter = model::DataCenter::getInstance();
    barrages = dataCenter->getBarrageData();
}

void PlayerPage::clearBulletScreenItems()
{
    //seek 后旧位置的弹幕不该继续飞，否则会和落点新投的重复
    for(QWidget* track : {top, middle, bottom})
        for(BulletScreenItem* item : track->findChildren<BulletScreenItem*>())
            item->deleteLater();
}

void PlayerPage::updateVideoInfoUI()
{
    ui->videoTitle->setText(videoInfo.videoTitle);
    ui->likeNum->setText(intToString(videoInfo.likeCount));
    ui->playNum->setText(intToString(videoInfo.playCount));
    ui->userNickName->setText(videoInfo.nickName);
    ui->uploadTime->setText(formatDate(videoInfo.videoUpTime));
    QString curPlayTime = secondToTime(0);
    QString totalTime = secondToTime(qRound64(videoInfo.videoDuration/1000.0));
    ui->videoDuration->setText(curPlayTime+"/"+totalTime);
    if(videoInfo.videoDesc.size() > 200)
    {
        ui->videoDesc->setText(videoInfo.videoDesc.left(200)+"...");
        ui->videoDesc->setToolTip(videoInfo.videoDesc);
    }
    else
    {
        ui->videoDesc->setText(videoInfo.videoDesc);
    }
    ui->videoDesc->setStyleSheet("#videoDesc{font-size:14px;color:#DDDDDD;}");
}

void PlayerPage::updatePlayNum()
{
    if(model::VideoStatus::waitForChecking==videoInfo.videoStatus
    || model::VideoStatus::discard==videoInfo.videoStatus
    || model::VideoStatus::reject==videoInfo.videoStatus)
        return;

    //更新界面数据
    videoInfo.playCount++;
    ui->playNum->setText(intToString(videoInfo.playCount));

    //向服务器发送更新请求
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->setPlayNumberAsync(videoInfo.videoId);

    //注意更新缓存视频列表中的播放数
    auto videoList = dataCenter->getVideoListPtr();
    videoList->increasePlayNum(videoInfo.videoId);

    auto useVideoList = dataCenter->getUserVideoListPtr();
    if(!useVideoList->videoInfos.isEmpty())
        useVideoList->increasePlayNum(videoInfo.videoId);

    auto checkVideoList = dataCenter->getCheckVideoListPtr();
    if(!checkVideoList->videoInfos.isEmpty())
        checkVideoList->increasePlayNum(videoInfo.videoId);
    //通知videoBox更新播放数
    emit updateVideoBoxPlayNum();
}

void PlayerPage::showBulletScreen(double now)
{
    if(now <= lastSpawnTime)
        return;

    if(isStartBs)
    {
        //弹幕统一按标称速度飞行，宽度只影响全程时长，这样排好的车距不会被追上
        double pxPerSec = (top->width()+30*18)/(double)(bulletScreenDuration/1000.0);
        const int need = 4*18;
        auto dataCenter = model::DataCenter::getInstance();
        auto myselfInfo = dataCenter->getMyselfInfo();
        QString cur_user = myselfInfo->userId;
        //投放 (lastSpawnTime, now] 区间内的弹幕，弹幕表按整秒索引
        for(auto it = barrages.upperBound((int64_t)lastSpawnTime);
             it != barrages.end() && it.key() <= now; ++it)
        {
            QList<model::BarrageInfo>& list = it.value();

            for(int i=0;i < list.size();i++)
            {
                model::BarrageInfo bsInfo = list[i];
                QWidget* track = i%3==0 ? (QWidget*)top : (i%3==1 ? (QWidget*)middle : (QWidget*)bottom);

                //计划时刻和同轨前车让位时刻取较晚者，卡顿补投时自动往后排
                double startTime = bsInfo.playTime;
                for(BulletScreenItem* item : track->findChildren<BulletScreenItem*>())
                    startTime = qMax(startTime, item->clearanceTime(need));

                BulletScreenItem* bsItem = new BulletScreenItem(track);
                bsItem->setBulletScreenText(bsInfo.text);
                bsItem->adjustSize();
                double duration = (track->width() + bsItem->width())/pxPerSec;
                bsItem->setBulletScreenAniMation(startTime,duration);
                bsItem->updatePosition(now);

                if(bsInfo.userId == cur_user)
                    bsItem->showBorder();
            }
        }
    }
    //弹幕关着也要推进游标，否则重新打开会把积压的弹幕一次全倒出来
    lastSpawnTime = now;
}

void PlayerPage::mouseMoveEvent(QMouseEvent *event)
{
    noteChromeActivity();
    QPoint point = event->position().toPoint();
    if(ui->playHead->geometry().contains(point))
    {
        if(event->buttons()==Qt::LeftButton)
        {
            move(event->globalPosition().toPoint() - dragPos);
            return;
        }
    }
    QWidget::mouseMoveEvent(event);
}

void PlayerPage::changeEvent(QEvent *event)
{
    if(event->type()==QEvent::WindowStateChange)
    {
        ui->maxBtn->setIcon(QIcon(":/images/PlayPage/" + QString(isMaximized() ? "recover.png" : "maximize.png")));
        //弹幕窗口是独立顶层窗口，父窗口最小化时不会自己藏；
        //恢复时按弹幕开关决定要不要回来，关了弹幕就不显示
        if(bulletScreens)
        {
            if(isMinimized())
                bulletScreens->hide();
            else if(isStartBs)
                bulletScreens->show();
        }

        //加载指示也是顶层窗口，最小化时不会自己藏
        if(isMinimized())
        {
            if(spinnerDelay) spinnerDelay->stop();
            if(loadingSpinner) loadingSpinner->stop();
            chromeTimer->stop();
        }
        else
        {
            updateLoadingSpinner();
            if(isPlaying && !scrubbing)
                chromeTimer->start();
        }
    }
    QWidget::changeEvent(event);
}

void PlayerPage::setChromeProgress(double t)
{
    chromeProgress = t;
    //60/186 与 .ui 中 playHead/playControlBox 的固定高度一致
    ui->playHead->setFixedHeight(qRound(60*t));
    ui->playControlBox->setFixedHeight(qRound(186*t));
}

void PlayerPage::showChrome()
{
    chromeTimer->stop();
    ui->screen->unsetCursor();
    //已在展开途中就不重启动画，避免鼠标持续移动时动画反复回退
    bool expanding = chromeAnim->state() == QAbstractAnimation::Running
                     && chromeAnim->endValue().toDouble() > 0.5;
    if((chromeHidden || chromeProgress < 1.0) && !expanding)
    {
        chromeHidden = false;
        chromeAnim->stop();
        chromeAnim->setStartValue(chromeProgress);
        chromeAnim->setEndValue(1.0);
        chromeAnim->start();
    }
    chromeHidden = false;
    if(isPlaying && !scrubbing)
        chromeTimer->start();
}

void PlayerPage::hideChrome()
{
    if(chromeHidden)
        return;
    chromeHidden = true;
    chromeTimer->stop();
    chromeAnim->stop();
    chromeAnim->setStartValue(chromeProgress);
    chromeAnim->setEndValue(0.0);
    chromeAnim->start();
    //沉浸观看时画面区不显示鼠标，任何活动即恢复
    ui->screen->setCursor(Qt::BlankCursor);
}

void PlayerPage::noteChromeActivity()
{
    if(chromeHidden || chromeProgress < 1.0)
        showChrome();
    else if(isPlaying && !scrubbing && !seeking && !loading)
        chromeTimer->start();
}

void PlayerPage::onChromeHideTimeout()
{
    if(!isVisible() || !isPlaying || scrubbing || seeking || loading || ended)
        return;
    //音量/倍速弹窗开着，或正在输入弹幕：不隐藏
    if(volume->isVisible() || playSpeed->isVisible() || ui->bulletScreenText->hasFocus())
    {
        chromeTimer->start();
        return;
    }
    //其余情况一律收起（B站/播放器惯例：静止即隐藏，动鼠标即回来），
    //不再因鼠标停在黑边上而永不隐藏
    hideChrome();
}
