#ifndef MYSELFWIDGET_H
#define MYSELFWIDGET_H

#include <QWidget>

namespace Ui {
class MyselfWidget;
}

class MyselfWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyselfWidget(QWidget *parent = nullptr);
    ~MyselfWidget();
private:
    void initUI();
private slots:
    void onAvatarBtnClicked();
    void onSettingBtnClicked();
    //上传视频按钮槽函数
    void onUploadVideoBtnClicked();

signals:
    //切换到上传视频页面
    void switchUploadVideoPage(int pageIndex);

private:
    Ui::MyselfWidget *ui;
};

#endif // MYSELFWIDGET_H
