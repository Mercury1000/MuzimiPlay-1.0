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
    void play();
    void pause();
    void setPlaySpeed(double speed);
    void setMute(bool isMuted);
    void setVolume(int64_t volume);
    void setCurrentTimePos(int64_t seconds);

private:
    void handleMpvEvents(mpv_event* event);
private slots:
    void onMpvEvents();
signals:
    //mpv触发事件时，在回调函数发送此信号，由用户处理mpv的事件
    void mpvEvents();
    //pos-time改变
    void playPositionChanged(int64_t playtime);
private:
    mpv_handle* mpv=nullptr;
};

#endif // MPVPLAYER_H
