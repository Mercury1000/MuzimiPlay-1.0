#include "videobox.h"
#include "ui_videobox.h"
#include "util.h"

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

    playerPage->show();
}
