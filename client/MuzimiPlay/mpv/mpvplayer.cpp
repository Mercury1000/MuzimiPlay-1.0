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

    //播到片尾保留最后一帧，否则 END_FILE 后画面会被清成黑屏
    mpv_set_option_string(mpv,"keep-open","yes");

    //订阅属性：time-pos
    mpv_observe_property(mpv,0,"time-pos",MPV_FORMAT_DOUBLE);
    //keep-open 下播完不发 END_FILE，靠这个属性判断播到片尾
    mpv_observe_property(mpv,0,"eof-reached",MPV_FORMAT_FLAG);

    //设置回调函数并绑定信号槽函数
    mpv_set_wakeup_callback(mpv,wakeup,this);
    //必须排队：唤醒回调可能在 mpv_initialize() 内部重入调用，直连会让 onMpvEvents 在 init 期间
    //空手而归（事件队列还没就绪），唯一一次唤醒就此吞掉，此后队列再满也不会再唤醒
    connect(this,&MpvPlayer::mpvEvents,this,&MpvPlayer::onMpvEvents,Qt::QueuedConnection);

    //初始化mpv
    if(mpv_initialize(mpv) < 0)
    {
        LOG() << "mpv实例初始化失败";
        mpv_destroy(mpv);
        mpv = nullptr;
        return;
    }

    //初始化期间的属性事件可能已经用掉了唯一一次唤醒（那时信号还没接上），队列就此永远非空、
    //不再触发唤醒；这里主动排队收一次，把队列清空
    QMetaObject::invokeMethod(this,&MpvPlayer::onMpvEvents,Qt::QueuedConnection);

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
    //服务器的 m3u8 走 downloadVideo?fileId=... 这种没有 .m3u8 后缀的 URL，
    //ffmpeg 会以"非标准扩展名/非标准 MIME"为由拒绝识别 HLS，mpv 于是退化成
    //把每个分片当独立文件播：time-pos 每片归零，每片结尾还发一次 EOF。
    //按文件指定 lavf 格式即可绕过探测；写成每文件选项，不影响其他文件
    const char* args[] = {"loadfile",fileName.data(),"replace","-1",
                          "demuxer-lavf-format=hls",NULL};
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
            else if(strcmp(eventProperty->name,"eof-reached")==0)
            {
                if(*(int*)eventProperty->data)
                    emit playEnded();
            }
            break;
        }
        case MPV_EVENT_PLAYBACK_RESTART:
        {
            //seek/起播/恢复后第一帧真正出画面的时刻
            emit seekFinished();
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
            LOG () << "mpv关闭";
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
