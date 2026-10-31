#include "videobox.h"
#include "ui_videobox.h"
#include "util.h"
#include "toast.h"
#include <QDir>
#include <model/datacenter.h>

VideoBox::VideoBox(const model::VideoInfo &videoInfo, QWidget *parent)
    : QWidget(parent)
    , videoInfo(videoInfo)
    , ui(new Ui::VideoBox)
{
    ui->setupUi(this);
    ui->delVideoBtn->hide();

    //给视频封面、视频标题控件安装事件拦截器
    ui->imageBox->installEventFilter(this);
    ui->videoTitle->installEventFilter(this);
    updateVideoInfoUI();

    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,&VideoBox::getVideoImageDone);
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,&VideoBox::getUserAvatarDone);
    connect(dataCenter,&model::DataCenter::getVideoBarrageDone,this,&VideoBox::getVideoBarrageDone);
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
    //注意imageBox是QWidget，没有提供直接设置图片的接口
    //只能通过画笔类进行图片绘制
    if(videoCover.isNull())
        return;

    //true:控件在每次绘制时会自动使用调色板中的画刷来自动填充背景
    ui->imageBox->setAutoFillBackground(true);

    QPalette palette = ui->imageBox->palette();
    //需要缩放图片以适配控件大小
    //缩放结果只用于本次画刷，别覆盖原图（每次重绘都会再重采样一次，越刷越糊）
    QPixmap scaledCover = videoCover.scaled(ui->imageBox->size(),Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
    QBrush brush(scaledCover);
    palette.setBrush(QPalette::Window,brush);
    ui->imageBox->setPalette(palette);
}

void VideoBox::onPlayClicked()
{
    //双击封面会连触发两次，上一页还没关就再开一个；close() 会走 closeEvent 把旧页销毁
    if(playerPage != nullptr)
        playerPage->close();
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

    videoCover.loadFromData(imageData);
    repaint();
}

void VideoBox::getUserAvatarDone(const QString &userAvatarId, QByteArray imageData)
{
    if(userAvatarId != videoInfo.userAvatarId)
        return;

    userAvatarData = imageData;
    userAvatar =makeRoundIcon(imageData,ui->userIcon->width()/2).pixmap(ui->userIcon->size());
    ui->userIcon->setPixmap(userAvatar);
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

void VideoBox::showDelBtn()
{
    ui->delVideoBtn->show();
}

void VideoBox::updateVideoInfoUI()
{
    ui->videoTitle->setText(videoInfo.videoTitle);
    ui->likeNum->setText(intToString(videoInfo.likeCount));
    ui->playNum->setText(intToString(videoInfo.playCount));
    ui->userName->setText(videoInfo.nickName);
    ui->uploadTime->setText(videoInfo.videoUpTime);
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
