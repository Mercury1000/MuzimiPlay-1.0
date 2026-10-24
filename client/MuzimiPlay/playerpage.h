#ifndef PLAYERPAGE_H
#define PLAYERPAGE_H

#include <QWidget>
#include <QMouseEvent>
#include <QTimer>
#include <QElapsedTimer>
#include "volume.h"
#include "playspeed.h"
#include "mpv/mpvplayer.h"
#include <QFrame>
#include "bulletscreenitem.h"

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
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void startPlaying(const QString& videoPath);
private slots:
    void onPlayBtnClicked();
    void onVolumeBtnClicked();
    void onPopupHideCheck();
    void onLikeBtnClicked();
    void onPlaySpeedChanged(double speed);
    void onSetVolume(int v);
    void onPlayPositonChanged(double pos);
    void onPlayClockTick();
    void onPlayEnded();
    void onSetPlayProgress(double playRatio);
    void onBulletScreenBtnToggled(bool opened);
    void onSendBulletScreenBtnClicked(const QString& text);

private:
    //按按钮位置摆放音量/倍速弹窗：水平居中按钮，底部贴在按钮上方 8px
    void positionVolumePopup();
    void positionSpeedPopup();
    //根据静音状态刷新音量按钮图标
    void updateVolumeBtnIcon();
    QString secondToTime(int64_t seconds);
    //当前视频位置：暂停时就是锚点，播放时用单调时钟在两次锚点之间外推
    double currentPlayPos() const;
    //初始化弹幕显示区域
    void initBulletScreenArea();
    //把弹幕窗口对齐到 screen 左上角：screen 就是 playHead 下面那一格，对齐它即天然紧挨
    void positionBulletScreenArea();
    //加载弹幕数据
    void loadBulletScreenData();
    //显示弹幕：投放 (lastSpawnTime, now] 区间内的弹幕
    void showBulletScreen(double now);
    //清掉屏上所有弹幕（seek 时用）
    void clearBulletScreenItems();

private:
    Ui::PlayerPage *ui;
    QPoint dragPos;
    Volumn* volume;
    PlaySpeed* playSpeed;
    QTimer* popupHideTimer;   //鼠标离开按钮和弹窗后，延时关闭弹窗

    MpvPlayer* mpvPlayer;
    bool isPlaying = false;  //播放状态：默认暂停状态
    bool isMuted = false;    //静音状态: 默认开启声音
    bool ended = false;      //这一遍播到片尾了，再点播放要重载
    QString videoPath;
    int64_t playtime = -1;   //整秒，弹幕按整秒索引

    //平滑播放时钟：mpv 只在 time-pos 变化时给锚点，两次锚点之间靠单调时钟外推
    int totalSeconds = 10;
    double playPos = 0;         //最新锚点（秒，带小数）
    double speedRate = 1.0;     //倍速，外推时要乘上
    double lastPublishedPos = -1;
    QElapsedTimer sinceTick;    //距离上次锚点过了多久
    QTimer* playClock;          //60Hz 时钟，进度条/弹幕共用
    double lastSpawnTime = -1;  //投放游标：这一时刻之前的弹幕都已经投过

    //弹幕相关信息
    bool isStartBs = true;
    QDialog* bulletScreens = nullptr;
    QFrame* top = nullptr;
    QFrame* middle = nullptr;
    QFrame* bottom = nullptr;
    int bulletScreenDuration=10000;
    //临时保存弹幕数据  key:弹幕发送时间 ,value:此发送时间的所有弹幕
    QMap<int64_t,QList<BulletScreenInfo>> bulletScreenMap;
};

#endif // PLAYERPAGE_H
