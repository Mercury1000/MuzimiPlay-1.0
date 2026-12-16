#ifndef MYSELFWIDGET_H
#define MYSELFWIDGET_H

#include <QWidget>
#include <QPushButton>
#include "login.h"
#include "ripplepushbutton.h"

namespace Ui {
class MyselfWidget;
}

class MyselfWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyselfWidget(QWidget *parent = nullptr);
    ~MyselfWidget();
    // 获取当前用户信息
    void getMyselfInfo();
    void getOtherUserInfo(const QString& userId);
    void loadMyselfInfo();
    void loadOtherUserInfo(const QString& userId);
private:
    void initUI();
    void connectSignalAndSlot();
    void hideWidget(bool ishide);
    void getUserVideoList(const QString& userId,int pageIndex);
    void clearVideoList();

private slots:
    void onAvatarBtnClicked();
    void onSettingBtnClicked();
    void onUploadVideoBtnClicked();
    void onNickNameBtnClicked();
    void onQuitBtnClicked();
    void onAttentionBtnClicked();
    void getMyselfInfoDone();
    void getOtherUserInfoDone();
    void getAvatarDone(const QString& photoFileId,QByteArray imageData);
    void uploadAvatarDone1(const QString& fileId,QWidget* who);
    void uploadAvatarDone2();
    void getUserVideoListDone(const QString& userId,const QString &whichPage);
    void getUserVideoListFailed(const QString& whichPage);
    void onScrollBarValueChanged(int value);
    void deleteVideo(const QString& videoId);
    void deleteVideoDone(const QString& videoId);
    void newAttentionDone();
    void delAttentionDone();
    void newAttentionFailed();
    void delAttentionFailed();
    void logoutDone();
    void setNicknameDone(const QString& nickname);

signals:
    //切换到上传视频页面
    void switchUploadVideoPage(const QString& videoPath);

private:
    Ui::MyselfWidget *ui;
    QString currentViewUserId; //记录当前页是哪个用户，为空表示自己
    bool isUserVideoListLoading = false;
    QString pendingAttentionUserId;
    bool pendingAttentionStatus = false;
    Login* login;
};


////////////////////////////////////
//关注按钮
class AttentionButton : public RipplePushButton {
    Q_OBJECT
public:
    explicit AttentionButton(QWidget *parent = nullptr);
    void changeStatus(bool isAttentioned);
    bool isAttentioned() const;
private:
    bool isAttentionedStatus = false; // 是否被关注
};
////////////////////////////////////

#endif // MYSELFWIDGET_H
