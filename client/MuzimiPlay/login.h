#ifndef LOGIN_H
#define LOGIN_H

#include <QWidget>

namespace Ui {
class Login;
}

class Login : public QWidget
{
    Q_OBJECT

public:
    explicit Login(QWidget *parent = nullptr);
    ~Login();
    void reset();
private slots:
    //密码登录
    void onPasswordBtnClicked();
    //立即注册
    void onRegisterBtnClicked();
    //密码登录
    void onLoginBtnClicked();
    void onLoginWithPasswordDone(bool isSuccess,const QString& reason);

    //邮箱注册、登录
    void onEmailBtnClicked();
    //邮箱格式检验
    void onEmailNumTextChanged();
    //获取验证码
    void onAuthcodeBtnClicked();
    //邮箱注册/登录
    void onLoginAndRegisterBtnClicked();
    void onAuthCodeDone(const QString& authCodeId);
    void onLoginWithEmailDone(bool isSuccess,const QString& reason);

signals:
    void loginSuccess();
private:
    Ui::Login *ui;
    QString authCodeId;
};

#endif // LOGIN_H
