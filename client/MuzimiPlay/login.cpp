#include "login.h"
#include "ui_login.h"
#include <QRegularExpressionValidator>
#include "model/datacenter.h"
#include "toast.h"
#include "util.h"

Login::Login(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Login)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowModal,true);

    //默认显示短信登录
    ui->messageWidget->show();
    ui->passwordWidget->hide();

    //手机号限制
    QRegularExpression regExp("^1\\d{10}$");
    QValidator* validator = new QRegularExpressionValidator(regExp,this);
    ui->phoneNum->setValidator(validator);

    ui->authcodeBtn->setEnabled(false);

    //验证码限制
    QIntValidator* intValidator =new QIntValidator(0,999999,ui->authcode);
    ui->authcode->setValidator(intValidator);
    ui->authcode->setMaxLength(6);

    connect(ui->min,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->quit,&QPushButton::clicked,this,&QWidget::close);
    connect(ui->messageBtn,&QPushButton::clicked,this,&Login::onMessageBtnClicked);
    connect(ui->passwordBtn,&QPushButton::clicked,this,&Login::onPasswordBtnClicked);
    connect(ui->authcodeBtn,&QPushButton::clicked,this,&Login::onAuthcodeBtnClicked);
    connect(ui->loginOrRegister,&QPushButton::clicked,this,&Login::onLoginAndRegisterBtnClicked);
    connect(ui->registerNow,&QPushButton::clicked,this,&Login::onRegisterBtnClicked);
    connect(ui->loginNow,&QPushButton::clicked,this,&Login::onLoginBtnClicked);
    connect(ui->phoneNum,&QLineEdit::textChanged,this,&Login::onPhoneNumTextChanged);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::getAuthCodeDone,this,&Login::onAuthCodeDone);
    connect(dataCenter,&model::DataCenter::loginWithMessageDone,this,&Login::onLoginWithMessageDone);
    connect(dataCenter,&model::DataCenter::loginWithPasswordDone,this,&Login::onLoginWithPasswordDone);
}

Login::~Login()
{
    delete ui;
}

void Login::reset()
{
    ui->passwordNum->clear();
    ui->authcode->clear();
}

void Login::onPasswordBtnClicked()
{
    ui->messageWidget->hide();
    ui->passwordWidget->show();

    ui->passwordBtn->setStyleSheet("font-size : 22px;"
                                   "color : #4A7549;"
                                   "border : none;"
                                   "font-weight:bold;"
                                   "border-bottom: 6px solid #4A7549;");

    ui->messageBtn->setStyleSheet("font-size : 22px;"
                                  "color : #222222;"
                                  "border : none;"
                                  "border-bottom: 2px solid #CFE3C9;");
}

void Login::onMessageBtnClicked()
{
    ui->messageWidget->show();
    ui->passwordWidget->hide();

    ui->messageBtn->setStyleSheet("font-size : 22px;"
                                  "color : #4A7549;"
                                  "border : none;"
                                  "font-weight:bold;"
                                  "border-bottom: 6px solid #4A7549;");

    ui->passwordBtn->setStyleSheet("font-size : 22px;"
                                   "color : #222222;"
                                   "border : none;"
                                   "border-bottom: 2px solid #CFE3C9;");
}

void Login::onPhoneNumTextChanged()
{
    int count = ui->phoneNum->text().length();
    if(count==11)
    {
        ui->authcodeBtn->setEnabled(true);
        ui->authcodeBtn->setStyleSheet("color:#4A7549;"
                                       "font-size:18px;"
                                       "font-weight:bold;"
                                       "border:none;");
    }
    else
    {
        ui->authcodeBtn->setEnabled(false);
        ui->authcodeBtn->setStyleSheet("color:#999999;"
                                       "font-size:18px;"
                                       "border:none;");
    }
}

void Login::onAuthcodeBtnClicked()
{
    //获取手机号
    QString phoneNum = ui->phoneNum->text();
    if(phoneNum.isEmpty())
        Toast::showMessage("手机号不能为空!");
    else{
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->getAuthCodeAsync(phoneNum);
        ui->authcodeBtn->setEnabled(false);
        QTimer* timer = new QTimer(this);
        int count = 30;
        ui->authcodeBtn->setText(QString::number(count--)+"s");
        connect(timer,&QTimer::timeout,this,[=]() mutable{
            if(count == 0){
                timer->stop();
                ui->authcodeBtn->setText("重新获取");
                ui->authcodeBtn->setEnabled(true);
                timer->deleteLater();
                return;
            }
            ui->authcodeBtn->setText(QString::number(count--)+"s");
        });
        timer->start(1000);
    }
}

void Login::onLoginAndRegisterBtnClicked()
{
    QString phoneNum = ui->phoneNum->text();
    QString authcode = ui->authcode->text();
    if(phoneNum.isEmpty())
    {
        Toast::showMessage("手机号不能为空!");
        return;
    }
    if(authcode.isEmpty())
    {
        Toast::showMessage("验证码不能为空!");
        return;
    }
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->loginWithMessageAsync(phoneNum,authcode,authCodeId);
}

void Login::onAuthCodeDone(const QString &authCodeId)
{
    this->authCodeId = authCodeId;
    LOG()<< "收到验证码，验证码id为："<< authCodeId;
}

void Login::onLoginWithMessageDone(bool isSuccess, const QString &reason)
{
    if(isSuccess){
        emit loginSuccess();
        close();
    }else{
        Toast::showMessage(reason);
    }
}

void Login::onRegisterBtnClicked()
{
    ui->registerNow->setStyleSheet("#registerNow{"
                                   "color : #FFFFFF;"
                                   "background-color : #4A7549;"
                                   "border-radius : 36px;}");

    ui->loginNow->setStyleSheet("#loginNow{"
                                "color : #222222;"
                                "border-radius : 36px;"
                                "border: 1px solid #DDDDDD;}");
    onMessageBtnClicked();
}

void Login::onLoginBtnClicked()
{
    ui->loginNow->setStyleSheet("#loginNow{"
                                   "color : #FFFFFF;"
                                   "background-color : #4A7549;"
                                   "border-radius : 36px;}");

    ui->registerNow->setStyleSheet("#registerNow{"
                                "color : #222222;"
                                "border-radius : 36px;"
                                "border: 1px solid #DDDDDD;}");

    QString accountNum = ui->accountNum->text();
    QString password = ui->passwordNum->text();
    if(accountNum.isEmpty())
    {
        Toast::showMessage("账号不能为空!");
        return;
    }
    if(password.isEmpty())
    {
        Toast::showMessage("密码不能为空!");
        return;
    }

    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->loginWithPasswordAsync(accountNum,password);
}

void Login::onLoginWithPasswordDone(bool isSuccess, const QString &reason)
{
    if(isSuccess){
        emit loginSuccess();
        close();
    }else{
        Toast::showMessage(reason);
    }
}
