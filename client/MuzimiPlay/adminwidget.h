#ifndef ADMINWIDGET_H
#define ADMINWIDGET_H

#include <QWidget>

namespace Ui {
class AdminWidget;
}

class AdminWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AdminWidget(QWidget *parent = nullptr);
    ~AdminWidget();
private slots:
    void onCheckBtnClicked();
    void onRoleBtnClicked();
private:
    Ui::AdminWidget *ui;
    const QString checkedStyle  =  " QPushButton{"
                                   " background-color: #f7fbf1;"
                                   " font-size: 14px;"
                                   " color: #4A7549;"
                                   " border:none;"
                                   " border-bottom: 2px solid #4A7549 ;"
                                   " font-family:微软雅黑;"
                                   " font-weight:bold;}";

    const QString unCheckedStyle = " QPushButton{"
                                   " background-color: #f7fbf1;"
                                   " font-size: 14px;"
                                   " color: #666666;"
                                   " border:none;"
                                   " border-bottom: 2px solid #DDDDDD ;"
                                   " font-family:微软雅黑;"
                                   " font-weight:bold;}";
};

#endif // ADMINWIDGET_H
