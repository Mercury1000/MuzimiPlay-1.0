#ifndef UPLOADVIDEOPAGE_H
#define UPLOADVIDEOPAGE_H

#include <QWidget>

namespace Ui {
class UploadVideoPage;
}

class UploadVideoPage : public QWidget
{
    Q_OBJECT

public:
    explicit UploadVideoPage(QWidget *parent = nullptr);
    ~UploadVideoPage();

private slots:
    //提交按钮槽函数
    void onCommitBtnClicked();
    //标题 QLineEdit::textChanged 信号对应槽函数
    void onLineEditTextChanged(const QString& text);
    //简介 QPlainTextEdit::textChanged 信号对应槽函数
    void onPlainEditTextChanged();
    //更改视频封面图按钮槽函数
    void onChangeBtnClicked();

signals:
    //切换到我的页面信号
    void switchMySelfPage(int pageIndex);

private:
    Ui::UploadVideoPage *ui;
};

#endif // UPLOADVIDEOPAGE_H
