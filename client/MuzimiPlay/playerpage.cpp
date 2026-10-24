#include "playerpage.h"
#include "ui_playerpage.h"
#include <QEvent>
#include <QCursor>
#include <QIcon>
#include "login.h"
#include "toast.h"
#include <QShortcut>
#include "util.h"

PlayerPage::PlayerPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PlayerPage)
{
    ui->setupUi(this);
    volume = new Volumn(this);
    playSpeed = new PlaySpeed(this);
    mpvPlayer = new MpvPlayer(ui->screen);

    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_ShowModal);

    connect(ui->minBtn,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->maxBtn,&QPushButton::clicked,this,[this](){
        if(isMaximized())
            showNormal();
        else
            showMaximized();
    });

    connect(ui->quitBtn,&QPushButton::clicked,this,&QWidget::close);
    connect(ui->playBtn,&QPushButton::clicked,this,&PlayerPage::onPlayBtnClicked);
    connect(ui->volumeBtn,&QPushButton::clicked,this,&PlayerPage::onVolumeBtnClicked);
    connect(volume,&Volumn::volumeChanged,this,&PlayerPage::onSetVolume);

    onSetVolume(volume->getVolume());

    //鼠标移入音量/倍速按钮时弹出对应弹窗
    ui->volumeBtn->installEventFilter(this);
    ui->speedBtn->installEventFilter(this);

    //延时关闭弹窗：鼠标离开按钮和弹窗后再隐藏，移动到弹窗途中不会闪退
    popupHideTimer = new QTimer(this);
    popupHideTimer->setInterval(250);
    connect(popupHideTimer,&QTimer::timeout,this,&PlayerPage::onPopupHideCheck);

    //平滑播放时钟：进度条和弹幕都按它刷新，不再各自等 mpv 的整秒回调
    playClock = new QTimer(this);
    playClock->setTimerType(Qt::PreciseTimer);
    playClock->setInterval(8);

    connect(playClock,&QTimer::timeout,this,&PlayerPage::onPlayClockTick);
    sinceTick.start();
    playClock->start();

    //弹幕开关：默认开启，checked 表示弹幕开启
    ui->bulletScreenBtn->setCheckable(true);
    ui->bulletScreenBtn->setChecked(true);
    connect(ui->bulletScreenBtn,&QPushButton::toggled,this,&PlayerPage::onBulletScreenBtnToggled);
    connect(ui->bulletScreenText,&BarrageEdit::sendBulletScreen,this,&PlayerPage::onSendBulletScreenBtnClicked);
    connect(ui->likeImageBtn,&QPushButton::clicked,this,&PlayerPage::onLikeBtnClicked);
    connect(playSpeed,&PlaySpeed::setPlaySpeed,this,&PlayerPage::onPlaySpeedChanged);
    connect(mpvPlayer,&MpvPlayer::playPositionChanged,this,&PlayerPage::onPlayPositonChanged);
    connect(mpvPlayer,&MpvPlayer::playEnded,this,&PlayerPage::onPlayEnded);
    connect(ui->videoSlider,&playSlider::setPlayProgress,this,&PlayerPage::onSetPlayProgress);

    //播放按钮绑定快捷键空格
    QShortcut* shortcut = new QShortcut(ui->playBtn);
    shortcut->setKey(Qt::Key_Space);
    //设置快捷键行为：模拟播放按钮点击
    connect(shortcut,&QShortcut::activated,this,[this]()
    {
        ui->playBtn->animateClick();
    });

    initBulletScreenArea();
}

PlayerPage::~PlayerPage()
{
    delete ui;
    delete mpvPlayer;
}

void PlayerPage::mousePressEvent(QMouseEvent *event)
{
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

void PlayerPage::startPlaying(const QString &videoPath)
{
    loadBulletScreenData();
    this->videoPath=videoPath;
    //重载后从头开始：立刻把本地时钟归零，别让外推还挂在上一遍的结尾
    playPos = 0;
    sinceTick.restart();
    lastPublishedPos = -1;
    lastSpawnTime = -1;
    playtime = 0;
    ended = false;
    ui->videoDuration->setText(secondToTime(0)+"/"+secondToTime(totalSeconds));
    clearBulletScreenItems();

    mpvPlayer->startPlay(videoPath);
    //视频加载成功后默认会自动播放，先设置为暂停由用户选择播放
    mpvPlayer->pause();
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
    Login* login = new Login();
    Toast::showMessage("请先登录,登录完成后才能进行点赞操作",login);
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
    //只在值真的变化时才重启计时器，锚点抖动会把外推基准拉回去
    if(!qFuzzyCompare(pos, playPos))
    {
        //没走拖进度条的大跳变（键盘 seek 之类）也按 seek 处理，不补中间那些秒的弹幕
        if(qAbs(pos - playPos) > 1.5)
            lastSpawnTime = pos - 1.0;
        playPos = pos;
        sinceTick.restart();
    }

    int64_t seconds = (int64_t)pos;
    //DOUBLE 订阅下这个回调一秒会被调很多次，文本只在整秒变化时刷
    if(seconds != playtime)
    {
        playtime = seconds;
        ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(totalSeconds));
    }

    //兜底：正常以 mpv 的 EOF 事件为准，但片长写死时锚点可能直接越过它
    if(pos >= totalSeconds)
        onPlayEnded();
}

void PlayerPage::onPlayEnded()
{
    if(ended)
        return;

    ended = true;
    isPlaying = false;
    //最后一个锚点常停在 9.9 这种位置，播完要让进度条和时间都走到头
    playPos = totalSeconds;
    lastPublishedPos = -1;
    playtime = totalSeconds;
    ui->videoDuration->setText(secondToTime(playtime)+"/"+secondToTime(totalSeconds));
    ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));
}

double PlayerPage::currentPlayPos() const
{
    //暂停时没有推进，直接返回锚点；播放时用单调时钟外推，乘倍速
    if(!isPlaying)
        return playPos;

    double pos = playPos + sinceTick.elapsed()/1000.0*speedRate;
    //mpv 在结尾可能不再发新锚点，别让外推跑过片长
    return pos > totalSeconds ? totalSeconds : pos;
}

void PlayerPage::onPlayClockTick()
{
    double pos = currentPlayPos();
    //播放中进度条不回退：起播/缓冲时外推可能跑到锚点前面，锚点一到达会往回跳一下。
    //只挡小幅回退；超过 1.5s 说明是真的重新定位了，硬拦会让进度条卡住
    if(isPlaying && lastPublishedPos >= 0 && pos < lastPublishedPos
        && lastPublishedPos - pos < 1.5)
        pos = lastPublishedPos;

    //暂停时位置不变，不必每帧重画进度条和弹幕
    if(qFuzzyCompare(pos, lastPublishedPos))
        return;

    lastPublishedPos = pos;
    ui->videoSlider->setPlayStep(pos/totalSeconds);
    //投放本帧新跨过的整秒
    showBulletScreen(pos);

    //弹幕位置只由播放位置决定：视频暂停时 pos 不前进，弹幕自然冻住
    for(QWidget* track : {top, middle, bottom})
        for(BulletScreenItem* item : track->findChildren<BulletScreenItem*>())
            item->updatePosition(pos);
}

void PlayerPage::onSetPlayProgress(double playRatio)
{
    double seconds = totalSeconds*playRatio;
    if(ended && seconds<totalSeconds)
    {
        ended=false;
        isPlaying=true;
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/stop.png"));
        startPlaying(videoPath);
        mpvPlayer->play();
    }
    //立刻把本地时钟挪到目标位置，不然拖动后要等 mpv 回声，进度条会先弹回原处
    playPos = seconds;
    sinceTick.restart();
    lastPublishedPos = -1;
    //seek 不补中间那些秒，但落点这一秒的弹幕照投，会从屏幕中间冒出来
    lastSpawnTime = seconds - 1.0;
    clearBulletScreenItems();
    mpvPlayer->setCurrentTimePos(seconds);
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
    BulletScreenItem* bsItem = new BulletScreenItem(top);
    bsItem->setBulletScreenText(text);
    bsItem->showBorder();
    //用户发的弹幕从现在开始飞，标称时长按轨道宽度换算
    double duration = bulletScreenDuration/1000.0*top->width()/(double)(top->width()+30*18);
    bsItem->setBulletScreenAniMation(currentPlayPos(), duration);
    bsItem->updatePosition(currentPlayPos());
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
            startPlaying(videoPath);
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
    }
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

QString PlayerPage::secondToTime(int64_t seconds)
{
    QString time;
    int64_t hours =seconds/60/60,mins=seconds/60;
    seconds %=60;
    //小时存在才显示
    if(hours)
    {
        time+= QString::asprintf("%02lld:",hours);
    }
    //拼接分和秒
    time+= QString::asprintf("%02lld:%02lld",mins,seconds);
    return time;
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

    //以 screen 控件为基准，它就在 playHead 正下方（同一 VBox，spacing 与 margin 都是 0），
    //对齐它的左上角即紧挨 head，不用手算 head 高度
    int w = ui->screen->width();
    top->setFixedSize(w,38);
    middle->setFixedSize(w,38);
    bottom->setFixedSize(w,38);
    bulletScreens->setMinimumSize(w,38*3);
    bulletScreens->resize(w,38*3);
    bulletScreens->move(ui->screen->mapToGlobal(QPoint(0,0)));
}

void PlayerPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    //摆放完成后才让弹幕窗口露面，之后靠 move/resize 事件跟随
    positionBulletScreenArea();
    if(isStartBs) bulletScreens->show();
}

void PlayerPage::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    //弹幕窗口是独立顶层窗口，父窗口关闭/隐藏时不会跟着藏，必须自己收；
    //PlayerPage 实例被 VideoBox 复用，close() 只是隐藏，所以这里不能删它
    if(bulletScreens) bulletScreens->hide();
}

void PlayerPage::moveEvent(QMoveEvent *event)
{
    QWidget::moveEvent(event);
    positionBulletScreenArea();
}

void PlayerPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionBulletScreenArea();
}

void PlayerPage::loadBulletScreenData()
{
    QList<BulletScreenInfo> bulletScreenList;
    // 构造不同时间点的弹幕
    for(int i=1;i<=3;i++)
    {
        BulletScreenInfo bsItem("1000001", i, "我是弹幕"+QString::number(i));
        bulletScreenList.append(bsItem);
        bulletScreenMap.insert(bsItem.playtime, bulletScreenList);
        bulletScreenList.clear();
    }
    // 构造同一时间点的弹幕
    for(int i = 0; i < 4; ++i){
        BulletScreenInfo bsItem("1000001", 5, "我是弹幕"+QString::number(4+i));
        bulletScreenList.append(bsItem);
    }
    bulletScreenMap.insert(bulletScreenList[0].playtime, bulletScreenList);
}

void PlayerPage::clearBulletScreenItems()
{
    //seek 后旧位置的弹幕不该继续飞，否则会和落点新投的重复
    for(QWidget* track : {top, middle, bottom})
        for(BulletScreenItem* item : track->findChildren<BulletScreenItem*>())
            item->deleteLater();
}

void PlayerPage::showBulletScreen(double now)
{
    if(now <= lastSpawnTime)
        return;

    if(isStartBs)
    {
        //原来靠 x 偏移把同轨弹幕错开，现在位置只由时间决定，把偏移按标称速度折算成出发延迟
        double pxPerSec = (top->width()+30*18)/(double)(bulletScreenDuration/1000.0);

        //投放 (lastSpawnTime, now] 区间内的弹幕，弹幕表按整秒索引
        for(auto it = bulletScreenMap.upperBound((int64_t)lastSpawnTime);
             it != bulletScreenMap.end() && it.key() <= now; ++it)
        {
            QList<BulletScreenInfo>& list = it.value();
            int xTop = top->width(), xMiddle = middle->width(), xBottom = bottom->width();

            for(int i=0;i < list.size();i++)
            {
                BulletScreenInfo bsInfo = list[i];
                QWidget* track = nullptr;
                int* cursor = nullptr;
                if(i%3==0)      { track = top;    cursor = &xTop; }
                else if(i%3==1) { track = middle; cursor = &xMiddle; }
                else            { track = bottom; cursor = &xBottom; }

                BulletScreenItem* bsItem = new BulletScreenItem(track);
                bsItem->setBulletScreenText(bsInfo.text);

                double duration = bulletScreenDuration/1000.0*track->width()/(double)(track->width()+30*18);
                //startTime 可能早于 now（卡顿后补投），照投不丢弃，弹幕会从屏幕中间冒出来
                double startTime = bsInfo.playtime + (*cursor - track->width())/pxPerSec;
                bsItem->setBulletScreenAniMation(startTime,duration);
                bsItem->updatePosition(now);

                *cursor += bsItem->width() + 4*18;
            }
        }
    }
    //弹幕关着也要推进游标，否则重新打开会把积压的弹幕一次全倒出来
    lastSpawnTime = now;
}

void PlayerPage::mouseMoveEvent(QMouseEvent *event)
{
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
            if(isMinimized()){
                bulletScreens->hide();
                return;
            }

            if(isStartBs) bulletScreens->show();
        }
    }
    QWidget::changeEvent(event);
}
