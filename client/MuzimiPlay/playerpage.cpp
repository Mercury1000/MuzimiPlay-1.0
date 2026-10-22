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
    //Volumn 构造时那次 emit 还没接上信号，这里按滑块当前值补推一次
    onSetVolume(volume->getVolume());

    //鼠标移入音量/倍速按钮时弹出对应弹窗
    ui->volumeBtn->installEventFilter(this);
    ui->speedBtn->installEventFilter(this);

    //延时关闭弹窗：鼠标离开按钮和弹窗后再隐藏，移动到弹窗途中不会闪退
    popupHideTimer = new QTimer(this);
    popupHideTimer->setInterval(250);
    connect(popupHideTimer,&QTimer::timeout,this,&PlayerPage::onPopupHideCheck);

    //弹幕开关：默认开启，checked 表示弹幕开启
    ui->bulletScreenBtn->setCheckable(true);
    ui->bulletScreenBtn->setChecked(true);
    connect(ui->bulletScreenBtn,&QPushButton::toggled,this,[this](bool opened){
        ui->bulletScreenText->setEnabled(opened);
        ui->bulletScreenText->setPlaceholderText(opened ? "请输入文本..." : "已关闭弹幕");
    });

    connect(ui->likeImageBtn,&QPushButton::clicked,this,&PlayerPage::onLikeBtnClicked);
    connect(playSpeed,&PlaySpeed::setPlaySpeed,this,&PlayerPage::onPlaySpeedChanged);
    connect(mpvPlayer,&MpvPlayer::playPositionChanged,this,&PlayerPage::onPlayPositonChanged);
    connect(ui->videoSlider,&playSlider::setPlayProgress,this,&PlayerPage::onSetPlayProgress);

    //播放按钮绑定快捷键空格
    QShortcut* shortcut = new QShortcut(ui->playBtn);
    shortcut->setKey(Qt::Key_Space);
    //设置快捷键行为：模拟播放按钮点击
    connect(shortcut,&QShortcut::activated,this,[this]()
    {
        ui->playBtn->animateClick();
    });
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
    this->videoPath=videoPath;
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
    mpvPlayer->setPlaySpeed(speed);
}

void PlayerPage::onSetVolume(int v)
{
    mpvPlayer->setVolume(v);
}

void PlayerPage::onPlayPositonChanged(int64_t playtime)
{
    this->playtime = playtime;
    int totalSeconds=10;
    QString curPlayTime = secondToTime(playtime);
    QString totalTime = secondToTime(totalSeconds);
    ui->videoDuration->setText(curPlayTime+"/"+totalTime);

    ui->videoSlider->setPlayStep((double)playtime/totalSeconds);

    if(playtime==totalSeconds)
    {
        isPlaying=false;
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));
    }
}

void PlayerPage::onSetPlayProgress(double playRatio)
{
    int64_t seconds = 10* playRatio;
    if(playtime==10&&seconds<playtime)
    {
        isPlaying=true;
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/stop.png"));
        startPlaying(videoPath);
        mpvPlayer->play();
    }
    mpvPlayer->setCurrentTimePos(seconds);
}

void PlayerPage::onPlayBtnClicked()
{
    //初始为暂停态（播放三角）；点击后进入播放态，图标变为暂停两竖条，再次点击恢复
    isPlaying = !isPlaying;

    //视频播放/暂停
    if(isPlaying){
        if(playtime==10)
        {
            startPlaying(videoPath);
        }
        ui->playBtn->setIcon(QIcon(":/images/PlayPage/stop.png"));
        mpvPlayer->play();
    }
    else{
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
        ui->maxBtn->setIcon(QIcon(":/images/PlayPage/" + QString(isMaximized() ? "recover.png" : "maximize.png")));
    QWidget::changeEvent(event);
}
