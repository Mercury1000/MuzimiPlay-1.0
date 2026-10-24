#include "mpvplayer.h"
#include "util.h"

static void wakeup(void* ctx)
{
    MpvPlayer* mpv = (MpvPlayer*)ctx;
    emit mpv->mpvEvents();
}

MpvPlayer::MpvPlayer(QWidget *videoRenderWindow, QObject *parent)
  : QObject{parent}
{
    //程序区域设置
    //LC_NUMERIC:设置数字格式；"C":表示使用C标准的默认区域设置
    std::setlocale(LC_NUMERIC,"C");

    //创建mpv实例
    mpv = mpv_create();
    if(mpv == nullptr)
    {
        LOG() << "创建mpv实例失败";
        return;
    }

    //设置视频渲染窗口：将窗口id告知给mpv
    int64_t wid = videoRenderWindow->winId();
    mpv_set_option(mpv,"wid",MPV_FORMAT_INT64,&wid);
    //窗口属性...

    //订阅属性：time-pos
    //用MPV_FORMAT_DOUBLE而不是INT64：整秒精度做平滑时钟的锚点太粗，会一秒一跳
    mpv_observe_property(mpv,0,"time-pos",MPV_FORMAT_DOUBLE);

    //设置回调函数并绑定信号槽函数
    mpv_set_wakeup_callback(mpv,wakeup,this);
    connect(this,&MpvPlayer::mpvEvents,this,&MpvPlayer::onMpvEvents);

    //初始化mpv
    if(mpv_initialize(mpv) < 0)
    {
        LOG() << "mpv实例初始化失败";
        mpv_destroy(mpv);
        return;
    }

}

MpvPlayer::~MpvPlayer()
{
    if(mpv)
    {
        mpv_terminate_destroy(mpv);
    }
}

void MpvPlayer::startPlay(const QString &videoPath)
{
    const QByteArray fileName = videoPath.toUtf8();
    const char* args[] = {"loadfile",fileName.data(),NULL};//第三个参数表示以NULL结尾
    mpv_command_async(mpv,0,args); //传入视频路径
}

void MpvPlayer::play()
{
    int pause = 0;
    mpv_set_property_async(mpv,0,"pause",MPV_FORMAT_FLAG,&pause);
}

void MpvPlayer::pause()
{
    int pause = 1;
    mpv_set_property_async(mpv,0,"pause",MPV_FORMAT_FLAG,&pause);
}

void MpvPlayer::setPlaySpeed(double speed)
{
    mpv_set_property_async(mpv,0,"speed",MPV_FORMAT_DOUBLE,&speed);
}

void MpvPlayer::setMute(bool isMuted)
{
    int mute = isMuted;
    mpv_set_property_async(mpv,0,"mute",MPV_FORMAT_FLAG,&mute);
}


void MpvPlayer::setVolume(int64_t volume)
{
    mpv_set_property_async(mpv,0,"volume",MPV_FORMAT_INT64,&volume);
}

void MpvPlayer::setCurrentTimePos(double seconds)
{
    mpv_set_property_async(mpv,0,"time-pos",MPV_FORMAT_DOUBLE,&seconds);
}

void MpvPlayer::handleMpvEvents(mpv_event *event)
{
    switch (event->event_id)
    {
        case MPV_EVENT_PROPERTY_CHANGE:
        {
            mpv_event_property* eventProperty =(mpv_event_property*)event->data;
            //bug:在没有播放视频时，属性也可能发生改变，此时eventProperty->data为空
            if(eventProperty->data==nullptr)
                return;

            if(strcmp(eventProperty->name,"time-pos")==0)
            {
                //time-pos属性：播放时间改变
                double seconds = *((double*)eventProperty->data);
                //发送信号，通知界面更新当前播放时间
                emit playPositionChanged(seconds);
            }
            break;
        }
        case MPV_EVENT_END_FILE:
        {
            //重载/停止也会发这个事件，只有正常播到片尾才算"播完"
            mpv_event_end_file* endFile = (mpv_event_end_file*)event->data;
            if(endFile && endFile->reason == MPV_END_FILE_REASON_EOF)
                emit playEnded();
            break;
        }
        case MPV_EVENT_SHUTDOWN:
        {
            mpv_terminate_destroy(mpv);
            mpv=nullptr;
            break;
        }
        default:
            break;
        }
    }

void MpvPlayer::onMpvEvents()
{
    //循环处理mpv事件，直到mpv事件队列为空
    while(mpv)
    {
        mpv_event* event = mpv_wait_event(mpv,0);
        if(event->event_id==MPV_EVENT_NONE)
        {
            break;
        }
        else
            handleMpvEvents(event); //处理具体mpv事件
    }
}
