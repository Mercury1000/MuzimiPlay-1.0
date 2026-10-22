#ifndef PLAYERPAGE_H
#define PLAYERPAGE_H

#include <QWidget>
#include <QMouseEvent>
#include <QTimer>
#include "volume.h"
#include "playspeed.h"
#include "mpv/mpvplayer.h"

namespace Ui {
class PlayerPage;
}

class PlayerPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlayerPage(QWidget *parent = nullptr);
    ~PlayerPage();

    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void startPlaying(const QString& videoPath);
private slots:
    void onPlayBtnClicked();
    void onVolumeBtnClicked();
    void onPopupHideCheck();
    void onLikeBtnClicked();
    void onPlaySpeedChanged(double speed);
    void onSetVolume(int v);
    void onPlayPositonChanged(int64_t playtime);
    void onSetPlayProgress(double playRatio);

private:
    //按按钮位置摆放音量/倍速弹窗：水平居中按钮，底部贴在按钮上方 8px
    void positionVolumePopup();
    void positionSpeedPopup();
    //根据静音状态刷新音量按钮图标
    void updateVolumeBtnIcon();
    QString secondToTime(int64_t seconds);

private:
    Ui::PlayerPage *ui;
    QPoint dragPos;
    Volumn* volume;
    PlaySpeed* playSpeed;
    QTimer* popupHideTimer;   //鼠标离开按钮和弹窗后，延时关闭弹窗

    MpvPlayer* mpvPlayer;
    bool isPlaying = false;  //播放状态：默认暂停状态
    bool isMuted = false;    //静音状态: 默认开启声音

    QString videoPath;
    int64_t playtime;
};

#endif // PLAYERPAGE_H
