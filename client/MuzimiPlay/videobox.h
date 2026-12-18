#ifndef VIDEOBOX_H
#define VIDEOBOX_H

#include <QWidget>
#include <QPixmap>
#include <QPointer>
#include "playerpage.h"
#include "model/data.h"

namespace Ui {
class VideoBox;
}

class VideoBox : public QWidget
{
    Q_OBJECT

public:
    //flat=true：B站首页式无边框卡片流（封面直接落在页面上）；false：Kazumi 式软表面卡片
    explicit VideoBox(const model::VideoInfo& videoInfo,QWidget *parent = nullptr,bool flat = false);
    ~VideoBox();
    void showMoreBtn();
    //用户改昵称后同步卡片上的昵称显示
    void setNicknameOfVideoUser(const QString& nickname);
private:
    bool eventFilter(QObject* watched,QEvent* event);
    void paintEvent(QPaintEvent* ev);
    void updateVideoInfoUI();
    void setVideoImage(const QString& photoFIleId);
    void setUserAvatar(const QString& userAvatarId);
    void renderCover();
    void applyCoverBrush();
signals:
    void delVideo(const QString& videoId);
private slots:
    void onPlayClicked();
    void getVideoImageDone(const QString& imageId,QByteArray imageData);
    void getUserAvatarDone(const QString& userAvatarId,QByteArray imageData);
    void getVideoBarrageDone(const QString& videoId,bool isSuccess);
    void onUpdatePlayNum();
    void onUpdateLikeNum(int64_t likeNum);
    void onMoreBtnClicked();

private:
    Ui::VideoBox *ui;
    //播放页自己在关闭时 deleteLater，这里的指针必须是 QPointer，销毁后自动置空
    QPointer<PlayerPage> playerPage = nullptr;
    model::VideoInfo videoInfo;
    QImage coverSource;        //解码后的封面原图，缩放/圆角都交给工作线程
    QPixmap coverPixmap;       //已按 imageBox 尺寸缩放并裁好圆角的成品
    QSize coverPixmapSize;
    bool coverRenderPending = false;
    QPixmap userAvatar;
    QByteArray userAvatarData;   //头像原图，播放页按自己的尺寸重新裁圆
    bool flatMode = false;       //B站首页式平铺卡片
};

#endif // VIDEOBOX_H
