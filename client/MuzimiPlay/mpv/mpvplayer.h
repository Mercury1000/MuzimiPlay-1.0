#ifndef MPVPLAYER_H
#define MPVPLAYER_H

#include <QObject>
#include <QWidget>
#include "client.h"

class MpvPlayer : public QObject
{
    Q_OBJECT
public:
    explicit MpvPlayer(QWidget* videoRenderWindow=nullptr,QObject *parent = nullptr);
    ~MpvPlayer();
    void startPlay(const QString& videoPath);
    //后台加载视频（不播放、不强制解复用格式），用于只取时长等元数据
    void loadVideo(const QString& videoPath);
    void play();
    void pause();
    void setPlaySpeed(double speed);
    void setMute(bool isMuted);
    void setVolume(int64_t volume);
    void setCurrentTimePos(double seconds);
    //视频旋转：degrees 为 0/90/180/270（mpv 的 video-rotate 只支持这四个值）
    void setVideoRotate(int degrees);
    //获取视频首帧图
    static QString getVideoFirstFrame(const QString& videoPath);

private:
    void handleMpvEvents(mpv_event* event);
private slots:
    void onMpvEvents();
signals:
    //mpv触发事件时，在回调函数发送此信号，由用户处理mpv的事件
    void mpvEvents();
    //pos-time改变
    void playPositionChanged(double playtime);
    //正常播放到片尾（不含重载/停止）
    void playEnded();
    //seek/起播/恢复后第一帧已就绪，界面可以结束"缓冲锁定"
    void seekFinished();
    //获取到视频总时长
    void durationChanged(double duration);
    //文件打不开/解码失败，调用方要结束等待（不会再有时长或首帧事件）
    void loadFailed();
private:
    mpv_handle* mpv=nullptr;
};

#endif // MPVPLAYER_H
