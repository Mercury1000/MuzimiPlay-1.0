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
    explicit VideoBox(const model::VideoInfo& videoInfo,QWidget *parent = nullptr);
    ~VideoBox();

private:
    bool eventFilter(QObject* watched,QEvent* event);
    void paintEvent(QPaintEvent* ev);
    void showDelBtn();
    void updateVideoInfoUI();
    void setVideoImage(const QString& photoFIleId);
    void setUserAvatar(const QString& userAvatarId);

private slots:
    void onPlayClicked();
    void getVideoImageDone(const QString& imageId,QByteArray imageData);
    void getUserAvatarDone(const QString& userAvatarId,QByteArray imageData);
    void getVideoBarrageDone(const QString& videoId,bool isSuccess);
    void onUpdatePlayNum();
    void onUpdateLikeNum(int64_t likeNum);

private:
    Ui::VideoBox *ui;
    //播放页自己在关闭时 deleteLater，这里的指针必须是 QPointer，销毁后自动置空
    QPointer<PlayerPage> playerPage = nullptr;
    model::VideoInfo videoInfo;
    QPixmap videoCover;
    QPixmap userAvatar;
    QByteArray userAvatarData;   //头像原图，播放页按自己的尺寸重新裁圆
};

#endif // VIDEOBOX_H
