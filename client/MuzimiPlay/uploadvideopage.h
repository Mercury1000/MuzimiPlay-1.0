#ifndef UPLOADVIDEOPAGE_H
#define UPLOADVIDEOPAGE_H

#include <QWidget>
#include "mpv/mpvplayer.h"

namespace Ui {
class UploadVideoPage;
}

class UploadVideoPage : public QWidget
{
    Q_OBJECT

public:
    explicit UploadVideoPage(QWidget *parent = nullptr);
    ~UploadVideoPage();
    void setVideoTitle(const QString videoPath);
private slots:
    void onCommitBtnClicked();
    void onLineEditTextChanged(const QString& text);
    void onPlainEditTextChanged();
    void onChangeBtnClicked();
    //QComboBox中分类选项变化时的槽函数
    void onUpdateTags(const QString& kind);
    void uploadVideoDone(const QString& videoFileId);
    void getDurationDone(double duration);
    void loadVideoFailed();
private:
    void addTags(const QString& kind);
    void uploadPhoto(const QString& photoPath);
    void resetPage();
signals:
    //切换到我的页面信号
    void switchMySelfPage(int pageIndex);

private:
    Ui::UploadVideoPage *ui;
    QString videoFileId;
    QString videoPath;
    QString coverImageId;
    double duration;
    MpvPlayer* mpvPlayer = nullptr;

    bool isUploadVideoDone = false;
    bool isUploadPhotoDone = false;
    bool isGetDurationDone = false;
};

#endif // UPLOADVIDEOPAGE_H
