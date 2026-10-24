#ifndef BULLETSCREENITEM_H
#define BULLETSCREENITEM_H

#include <QFrame>
#include <QLabel>

class BulletScreenInfo{
public:
    QString userId; //发送弹幕的用户id
    QString videoId;
    int64_t playtime; //发送时间
    QString text;

    BulletScreenInfo(const QString& userId = "",int64_t playtime = 0,
                     const QString& text = "" ,const QString& videoId = "")
        : userId(userId)
        , videoId(videoId)
        , playtime(playtime)
        , text(text)
    {}
};

class BulletScreenItem : public QFrame
{
    Q_OBJECT
public:
    BulletScreenItem(QWidget *parent=nullptr);
    void setBulletScreenText(const QString &text);
    void showBorder();
    //startTime：这条弹幕在视频时间轴上的出现时刻（秒）；duration：飞完全屏所需秒数
    void setBulletScreenAniMation(double startTime,double duration);
    //按当前播放位置刷新横坐标，越界即销毁
    void updatePosition(double now);
private:
    QLabel* textLabel;
    double startTime = 0;
    double duration = 1;
    int trackWidth = 0;   //轨道宽度
    int travel = 0;       //从右边界外飞到左边界外的总像素距离
};

#endif // BULLETSCREENITEM_H
