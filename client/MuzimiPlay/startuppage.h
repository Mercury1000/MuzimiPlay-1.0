#ifndef STARTUPPAGE_H
#define STARTUPPAGE_H

#include <QDialog>
#include <QTimer>
class StartupPage : public QDialog
{
    Q_OBJECT
public:
    explicit StartupPage(QDialog *parent = nullptr);
    void startTimer();
    bool loginSuccess = false;
    bool loadUserInfoSuccess = false;
    //会话登录因网络不通等非会话无效原因失败，主界面需要给出提示
    bool offline = false;
};

#endif // STARTUPPAGE_H
