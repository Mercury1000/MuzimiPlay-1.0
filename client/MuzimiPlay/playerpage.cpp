#include "playerpage.h"
#include "ui_playerpage.h"
#include <QEvent>
#include <QCursor>
#include <QIcon>
#include "login.h"
#include "toast.h"

PlayerPage::PlayerPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PlayerPage)
{
    ui->setupUi(this);
    volume = new Volumn(this);
    playSpeed = new PlaySpeed(this);

    //播放/音量按钮用 setIcon 切换状态图标
    //图标字形高度约等于 hover 圆(36px)的 4 成，26 会把按钮占满
    ui->playBtn->setIconSize(QSize(14, 14));
    ui->playBtn->setIcon(QIcon(":/images/PlayPage/play.png"));
    ui->playBtn->setProperty("iconFile", "play.png");
    ui->volumeBtn->setIconSize(QSize(14, 14));
    ui->volumeBtn->setIcon(QIcon(":/images/PlayPage/volumn.png"));
    ui->volumeBtn->setProperty("iconFile", "volumn.png");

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


    //播放按钮：点击切换 播放/暂停 两种图标
    connect(ui->playBtn,&QPushButton::clicked,this,&PlayerPage::onPlayBtnClicked);

    //音量按钮：点击切换静音/取消静音（弹窗改为鼠标移入弹出，不再点击弹出）
    connect(ui->volumeBtn,&QPushButton::clicked,this,&PlayerPage::onVolumeBtnClicked);

    //拖动滑块改变音量时，同步静音状态与图标：拖到0即静音，离开0即恢复
    connect(volume,&Volumn::volumeChanged,this,[this](int v){
        isMuted = (v == 0);
        updateVolumeBtnIcon();
    });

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
}

PlayerPage::~PlayerPage()
{
    delete ui;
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

void PlayerPage::onPlayBtnClicked()
{
    //初始为暂停态（播放三角）；点击后进入播放态，图标变为暂停两竖条，再次点击恢复
    isPlaying = !isPlaying;
    QString icon = isPlaying ? "stop.png" : "play.png";
    ui->playBtn->setIcon(QIcon(":/images/PlayPage/" + icon));
    ui->playBtn->setProperty("iconFile", icon);
}

void PlayerPage::onVolumeBtnClicked()
{
    //点击静音：音量成员置0、图标切静音、滑块归底；再次点击取消静音，默认音量20
    isMuted = !isMuted;
    volume->setVolume(isMuted ? 0 : 20);
    updateVolumeBtnIcon();
}

void PlayerPage::updateVolumeBtnIcon()
{
    QString icon = isMuted ? "volume_closed.png" : "volumn.png";
    ui->volumeBtn->setIcon(QIcon(":/images/PlayPage/" + icon));
    ui->volumeBtn->setProperty("iconFile", icon);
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
