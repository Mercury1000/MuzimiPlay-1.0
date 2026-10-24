#include "videobox.h"
#include "ui_videobox.h"
#include "util.h"
#include <QDir>

VideoBox::VideoBox(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::VideoBox)
{
    ui->setupUi(this);
    ui->delVideoBtn->hide();

    //给视频封面、视频标题控件安装事件拦截器
    ui->imageBox->installEventFilter(this);
    ui->videoTitle->installEventFilter(this);
}

VideoBox::~VideoBox()
{
    delete ui;

    if(playerPage!=nullptr)
        delete playerPage;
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

void VideoBox::onPlayClicked()
{
    if(playerPage==nullptr)
        playerPage = new PlayerPage();
//显示播放窗口
    playerPage->show();
#ifdef TEST_UI
//先播放本地视频进行测试，后续是从服务器获取视频
//获取视频路径 :将路径交给playerPage完成视频播放
    QDir dir = QDir::current();
    dir.cdUp();
    dir.cdUp();
    QString videoPath = dir.absolutePath();
    videoPath += "/videos/movie.m3u8";
    playerPage->startPlaying(videoPath);
#endif
}

void VideoBox::showDelBtn()
{
    ui->delVideoBtn->show();
}
