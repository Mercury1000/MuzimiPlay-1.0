#include "videobox.h"
#include "ui_videobox.h"
#include "util.h"
#include "toast.h"
#include "uimotion.h"
#include <QDir>
#include <QMenu>
#include <model/datacenter.h>

VideoBox::VideoBox(const model::VideoInfo &videoInfo, QWidget *parent, bool flat)
    : QWidget(parent)
    , videoInfo(videoInfo)
    , ui(new Ui::VideoBox)
    , flatMode(flat)
{
    ui->setupUi(this);
    ui->delVideoBtn->hide();

    //B站：封面底部黑色半透明渐变遮罩托住白色统计字；圆角与封面裁切一致
    const int coverRadius = flatMode ? 8 : 12;
    ui->videoInfoBox->setStyleSheet(
        QString("#videoInfoBox{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
                "stop:0 rgba(0,0,0,0),stop:0.5 rgba(0,0,0,60),stop:1 rgba(0,0,0,150));"
                "border-bottom-left-radius:%1px;border-bottom-right-radius:%1px;}")
            .arg(coverRadius));
    //卡片悬浮时标题变主色（B站互动反馈）；flat 模式去掉卡壳，封面直接落在页面上
    setStyleSheet(QString("#VideoBox{background-color:%1;border-radius:12px;border:1px solid %2;}"
                          "#VideoBox:hover{border-color:%3;}"
                          "#VideoBox:hover #videoTitle{color:#4A7549;}")
                      .arg(flatMode ? "transparent" : "#FFFFFF",
                           flatMode ? "transparent" : "#E5EADF",
                           flatMode ? "transparent" : "#CFE3C9"));

    //给视频封面、视频标题控件安装事件拦截器
    ui->imageBox->installEventFilter(this);
    ui->videoTitle->installEventFilter(this);
    updateVideoInfoUI();

    connect(ui->delVideoBtn,&QPushButton::clicked,this,&VideoBox::onMoreBtnClicked);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,&VideoBox::getVideoImageDone);
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,&VideoBox::getUserAvatarDone);
    connect(dataCenter,&model::DataCenter::getVideoBarrageDone,this,&VideoBox::getVideoBarrageDone);
    //Kazumi 式卡片才有浮起投影；B站平铺流保持页面干净
    if(!flatMode)
        UiMotion::applyCardShadow(this);
}

VideoBox::~VideoBox()
{
    delete ui;

    if(playerPage!=nullptr)
        delete playerPage.data();
}

bool VideoBox::eventFilter(QObject *watched, QEvent *event)
{
    if(watched == ui->imageBox || watched== ui->videoTitle)
    {
        if(event->type() == QEvent::MouseButtonPress)
        {
            //显示播放窗口
            onPlayClicked();
            LOG() << "打开播放窗口";
            return true;
        }
    }

    //完成检测后交给基类处理
    return QObject::eventFilter(watched,event);
}

void VideoBox::paintEvent(QPaintEvent *ev)
{
    Q_UNUSED(ev);
    //注意imageBox是QWidget，没有提供直接设置图片的接口
    //只能通过调色板画刷进行图片绘制
    if(coverSource.isNull())
        return;

    if(!coverPixmap.isNull() && coverPixmapSize == ui->imageBox->size())
        return;

    //尺寸还没定或刚变过，重新交给工作线程画一张
    renderCover();
}

void VideoBox::renderCover()
{
    if(coverSource.isNull())
        return;

    const QSize target = ui->imageBox->size();
    if(target.isEmpty())
        return;
    if(coverRenderPending)
        return;

    coverRenderPending = true;
    QImage source = coverSource;
    const int radius = flatMode ? 8 : 12;
    runAsyncImageTask(this,[source,target,radius]{
        return makeRoundedCoverImage(source,target,radius);
    },[this,target](const QImage& image){
        coverRenderPending = false;
        if(image.isNull())
            return;
        //渲染期间控件尺寸变了，按新尺寸再来一次
        if(target != ui->imageBox->size())
        {
            renderCover();
            return;
        }
        coverPixmap = QPixmap::fromImage(image);
        coverPixmapSize = target;
        applyCoverBrush();
    });
}

void VideoBox::applyCoverBrush()
{
    //true:控件在每次绘制时会自动使用调色板中的画刷来自动填充背景
    ui->imageBox->setAutoFillBackground(true);

    QPalette palette = ui->imageBox->palette();
    palette.setBrush(QPalette::Window,QBrush(coverPixmap));
    ui->imageBox->setPalette(palette);
    ui->imageBox->update();
}

void VideoBox::onPlayClicked()
{
    playerPage = new PlayerPage(videoInfo);
    connect(playerPage,&PlayerPage::updateVideoBoxPlayNum,this,&VideoBox::onUpdatePlayNum);
    connect(playerPage,&PlayerPage::updateVideoBoxLikeNum,this,&VideoBox::onUpdateLikeNum);

    //先从服务器获取弹幕数据
    //播放视频放在获取弹幕成功的槽函数中
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->getVideoBarrageAsync(videoInfo.videoId);
}

void VideoBox::getVideoImageDone(const QString &imageId, QByteArray imageData)
{
    if(imageId != videoInfo.photoFileId)
        return;

    runAsyncImageTask(this,[imageData]{
        QImage image;
        image.loadFromData(imageData);
        return image;
    },[this](const QImage& image){
        if(image.isNull())
            return;
        coverSource = image;
        renderCover();
    });
}

void VideoBox::getUserAvatarDone(const QString &userAvatarId, QByteArray imageData)
{
    if(userAvatarId != videoInfo.userAvatarId)
        return;

    userAvatarData = imageData;
    int radius = ui->userIcon->width()/2;
    runAsyncImageTask(this,[imageData,radius]{
        return makeRoundImage(imageData,radius);
    },[this](const QImage& image){
        if(image.isNull())
            return;
        userAvatar = QPixmap::fromImage(image);
        ui->userIcon->setPixmap(userAvatar);
    });
}

void VideoBox::getVideoBarrageDone(const QString &videoId,bool isSuccess)
{
    if(videoId != videoInfo.videoId || playerPage==nullptr)
        return;
    //显示播放窗口
    playerPage->setUserAvatar(userAvatarData);
    playerPage->show();
    //从服务器下载m3u8文件并播放
    // auto dataCenter = model::DataCenter::getInstance();
    // dataCenter->downloadVideoAsync(videoInfo.videoFileId);

    // connect(dataCenter,&model::DataCenter::downloadVideoDone,this,
    // [=](const QString& videoFileId,const QString& m3u8FilePath)
    // {
    //     if(videoInfo.videoFileId!=videoFileId)
    //         return;
    //      playerPage->startPlaying(m3u8FilePath);
    // });
    if(!isSuccess)
        Toast::showMessage("弹幕加载失败!");

    playerPage->startPlaying();
}

void VideoBox::onUpdatePlayNum()
{
    videoInfo.playCount++;
    ui->playNum->setText(intToString(videoInfo.playCount));
}

void VideoBox::onUpdateLikeNum(int64_t likeNum)
{
    videoInfo.likeCount = likeNum;
    ui->likeNum->setText(intToString(likeNum));
}

void VideoBox::onMoreBtnClicked()
{
    QString style = "QMenu { "
                    "background-color:#FFFFFF;"
                    "border:none;"
                    "border-radius: 12px;"
                    "padding: 0; }";

    style += "QMenu::item { "
             "background-color: transparent;"
             "border: none; "
             "border-radius: 6px;"
             "min-width: 50px;"
             "min-height: 32px;"
             "font-family: 'Microsoft YaHei UI';"
             "font-size: 14px;"
             "color: #222222;"
             "padding-left: 16px;}";

    style += "QMenu::item:hover { "
             "background-color: #BCF0B4; "
             "color: #3B6939; }";

    style += "QMenu::item:selected { "
             "background-color: #4A7549; "
             "color: #FFFFFF; }";

    QMenu menu(this);
    menu.setStyleSheet(style);
    // 要想让 QMenu 圆角生效，需要设置下列两步操作
    // a) 去掉窗口框架和阴影
    menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint
                        | Qt::NoDropShadowWindowHint);
    // b) 设置透明度
    menu.setAttribute(Qt::WA_TranslucentBackground, true);

    // 添加菜单项
    menu.addAction("删除");

    // 在鼠标点击位置弹出菜单
    QPoint point = QCursor::pos();
    QAction* action = menu.exec(point);
    //action: 用户对菜单中指定菜单项进行操作后，exec会返回被操作菜单项的指针。未操作则返回空
    if(action && action->text() == "删除")
    {
        //发送删除信号
        emit delVideo(videoInfo.videoId);
    }
}

void VideoBox::showMoreBtn()
{
    ui->delVideoBtn->show();
}

void VideoBox::setNicknameOfVideoUser(const QString &nickname)
{
    videoInfo.nickName = nickname;
    ui->userName->setText(nickname);
}

void VideoBox::updateVideoInfoUI()
{
    ui->videoTitle->setText(videoInfo.videoTitle);
    ui->likeNum->setText(intToString(videoInfo.likeCount));
    ui->playNum->setText(intToString(videoInfo.playCount));
    ui->userName->setText(videoInfo.nickName);
    ui->uploadTime->setText(formatDate(videoInfo.videoUpTime));
    ui->videoDuration->setText(secondToTime(qRound64(videoInfo.videoDuration/1000.0)));

    //设置视频封面和用户头像
    setVideoImage(videoInfo.photoFileId);
    setUserAvatar(videoInfo.userAvatarId);
}

void VideoBox::setVideoImage(const QString &photoFIleId)
{
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->downloadPhotoAsync(photoFIleId);
}

void VideoBox::setUserAvatar(const QString &userAvatarId)
{
    if(userAvatarId.isEmpty())
    {
        ui->userIcon->setStyleSheet("border-image: url(:/images/homePage/profile.png);");
    }else{
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->downloadPhotoAsync(userAvatarId);
    }
}
