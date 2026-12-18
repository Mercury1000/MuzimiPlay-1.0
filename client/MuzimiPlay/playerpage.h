#ifndef PLAYERPAGE_H
#define PLAYERPAGE_H

#include <QWidget>
#include <QMouseEvent>
#include <QTimer>
#include <QElapsedTimer>
#include <QPointer>
#include "volume.h"
#include "playspeed.h"
#include "mpv/mpvplayer.h"
#include <QFrame>
#include "loadingspinner.h"
#include "model/data.h"
#include "login.h"

class QVariantAnimation;

namespace Ui {
class PlayerPage;
}

class PlayerPage : public QWidget
{
    Q_OBJECT

public:
    explicit PlayerPage(const model::VideoInfo& videoInfo,QWidget *parent = nullptr);
    ~PlayerPage();

    void startPlaying();
    void setUserAvatar(const QByteArray& imageData);
    //头像跳转：播放页保留实例，临时切为非模态，主窗口可置顶操作
    void setNonModal();
    //返回播放页：恢复应用级模态
    void setApplicationModal();
    //设置播放来源页面（如审核页 "systemPage"）：审核来源禁止点赞和发弹幕
    void setPlayPage(const QString& whichPage);
private:
    //全局只保留一个播放页：构造新页时把旧页关掉
    static QPointer<PlayerPage> activePage;

    //事件重载
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
signals:
    void updateVideoBoxPlayNum();
    void updateVideoBoxLikeNum(int64_t likeNum);
private slots:
    void onPlayBtnClicked();
    void onVolumeBtnClicked();
    void onPopupHideCheck();
    void onLikeBtnClicked();
    void onQuitBtnClicked();
    void onRotateLeftBtnClicked();
    void onRotateRightBtnClicked();
    //把当前播放进度和旋转角度写回 DataCenter（只写内存，关闭播放页时落盘）
    void savePlayRecord();
    void onPlaySpeedChanged(double speed);
    void onSetVolume(int v);
    void onPlayPositonChanged(double pos);
    void onPlayClockTick();
    void onPlayEnded();
    void onSetPlayProgress(double playRatio);
    void onSliderPressed();
    void onSliderMoved(double playRatio);
    void onSeekFinished();
    void onLoadFailed();
    void onBulletScreenBtnToggled(bool opened);
    void onSendBulletScreenBtnClicked(const QString& text);
    void onGetIsLikeVideoDone(const QString& videoId,bool isLike);
    void onAvatarBtnClicked();
    //沉浸模式：无鼠标活动超时，收起上下黑边
    void onChromeHideTimeout();

private:
    void connectSignalAndSlots();
    //按按钮位置摆放音量/倍速弹窗：水平居中按钮，底部贴在按钮上方 8px
    void positionVolumePopup();
    void positionSpeedPopup();
    //根据静音状态刷新音量按钮图标
    void updateVolumeBtnIcon();
    //当前视频位置：暂停时就是锚点，播放时用单调时钟在两次锚点之间外推
    double currentPlayPos() const;
    //初始化弹幕显示区域
    void initBulletScreenArea();
    //把弹幕窗口对齐到 screen 左上角：screen 就是 playHead 下面那一格，对齐它即天然紧挨
    void positionBulletScreenArea();
    //加载指示是无边框顶层窗口，位置要对齐到画面中心
    void positionLoadingSpinner();
    //按当前 seeking 状态显示/隐藏加载指示
    void updateLoadingSpinner();
    //加载弹幕数据
    void loadBulletScreenData();
    //显示弹幕：投放 (lastSpawnTime, now] 区间内的弹幕
    void showBulletScreen(double now);
    //清掉屏上所有弹幕（seek 时用）
    void clearBulletScreenItems();
    //更新视频信息
    void updateVideoInfoUI();
    //更新视频播放数
    void updatePlayNum();
    //沉浸模式：展开上下黑边并恢复鼠标，播放中重新计时
    void showChrome();
    //沉浸模式：收起上下黑边，画面铺满，隐藏画面区鼠标
    void hideChrome();
    //鼠标活动：黑边藏着就展开，已展开就重置隐藏倒计时
    void noteChromeActivity();
    //按进度 t(0~1) 设置上下黑边高度：60/186 与 .ui 固定高度一致
    void setChromeProgress(double t);

private:
    Ui::PlayerPage *ui;
    model::VideoInfo videoInfo;
    //播放页内部统一用秒：mpv 的 time-pos 也是秒，durationSec 只在构造时由毫秒换算一次
    double durationSec = 0;
    QPoint dragPos;
    Volumn* volume;
    PlaySpeed* playSpeed;
    QTimer* popupHideTimer;   //鼠标离开按钮和弹窗后，延时关闭弹窗

    MpvPlayer* mpvPlayer;
    bool isPlaying = false;  //播放状态：默认暂停状态
    bool isMuted = false;    //静音状态: 默认开启声音
    bool ended = false;      //这一遍播到片尾了，再点播放要重载
    bool scrubbing = false;  //正在拖进度条：这段时间进度条由鼠标决定，播放时钟让位，不然会打架
    bool seeking = false;    //seek 已发出、第一帧还没就绪：冻结外推，进度条停在目标位置
    bool loading = false;    //起播/换片已提交、首帧还没出来
    int64_t playtime = -1;   //整秒，弹幕按整秒索引

    //平滑播放时钟：mpv 只在 time-pos 变化时给锚点，两次锚点之间靠单调时钟外推，1s推的越多越丝滑
    double playPos = 0;         //最新锚点（秒，带小数）
    double speedRate = 1.0;     //倍速，外推时要乘上
    double lastPublishedPos = -1;
    QElapsedTimer sinceTick;    //距离上次锚点过了多久
    QTimer* playClock;          //60Hz 时钟，进度条/弹幕共用
    double lastSpawnTime = -1;  //投放游标：这一时刻之前的弹幕都已经投过

    //弹幕相关信息
    bool isStartBs = true;
    LoadingSpinner* loadingSpinner = nullptr;
    QTimer* spinnerDelay = nullptr;
    QDialog* bulletScreens = nullptr;
    QFrame* top = nullptr;
    QFrame* middle = nullptr;
    QFrame* bottom = nullptr;
    int bulletScreenDuration=10000;
    //临时保存弹幕数据  key:弹幕发送时间 ,value:此发送时间的所有弹幕
    QMap<int64_t,QList<model::BarrageInfo>> barrages;

    bool isUpdatePlayNum = false; //标记视频播放数是否更新
    bool isLike = false;
    int64_t likeCount = 0; //用来比对点赞数是否变化
    bool likeClicked = false; //用户已手动点赞：迟到的 judgeLike 响应不得再覆盖状态
    //播放来源页面（空为普通播放，"systemPage" 为管理员审核）
    QString whichPage;

    Login* login = nullptr;

    //沉浸模式（上下黑边自动隐藏）
    QTimer* chromeTimer = nullptr;        //无活动 2.5s 后收起黑边
    QVariantAnimation* chromeAnim = nullptr; //黑边高度 220ms 过渡
    double chromeProgress = 1.0;          //1=完全展开 0=完全收起
    bool chromeHidden = false;

    //当前旋转角度：只在 0/90/180/270 之间循环
    int rotateDeg = 0;
    //缓存恢复：起播后要跳到的上次位置（秒），0 表示从头播
    double pendingRestorePos = 0;
    //缓存恢复：等首帧就绪后只恢复一次
    bool restorePending = false;
};

#endif // PLAYERPAGE_H
