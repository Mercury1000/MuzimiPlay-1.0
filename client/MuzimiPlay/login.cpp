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

    //默认显示邮箱登录
    ui->emailWidget->show();
    ui->passwordWidget->hide();

    //邮箱限制
    QRegularExpression regExp(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    QValidator* validator = new QRegularExpressionValidator(regExp,this);
    ui->emailNum->setValidator(validator);

    ui->authcodeBtn->setEnabled(false);

    //验证码限制
    QIntValidator* intValidator =new QIntValidator(0,999999,ui->authcode);
    ui->authcode->setValidator(intValidator);
    ui->authcode->setMaxLength(6);

    connect(ui->min,&QPushButton::clicked,this,&QWidget::showMinimized);
    connect(ui->quit,&QPushButton::clicked,this,&QWidget::close);
    connect(ui->emailBtn,&QPushButton::clicked,this,&Login::onEmailBtnClicked);
    connect(ui->passwordBtn,&QPushButton::clicked,this,&Login::onPasswordBtnClicked);
    connect(ui->authcodeBtn,&QPushButton::clicked,this,&Login::onAuthcodeBtnClicked);
    connect(ui->loginOrRegister,&QPushButton::clicked,this,&Login::onLoginAndRegisterBtnClicked);
    connect(ui->registerNow,&QPushButton::clicked,this,&Login::onRegisterBtnClicked);
    connect(ui->loginNow,&QPushButton::clicked,this,&Login::onLoginBtnClicked);
    connect(ui->emailNum,&QLineEdit::textChanged,this,&Login::onEmailNumTextChanged);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::getAuthCodeDone,this,&Login::onAuthCodeDone);
    connect(dataCenter,&model::DataCenter::loginWithEmailDone,this,&Login::onLoginWithEmailDone);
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
    ui->emailWidget->hide();
    ui->passwordWidget->show();

    ui->passwordBtn->setStyleSheet("font-size : 20px;"
                                   "color : #4A7549;"
                                   "border : none;"
                                   "font-weight:bold;"
                                   "border-bottom: 6px solid #4A7549;");

    ui->emailBtn->setStyleSheet("font-size : 20px;"
                                  "color : #222222;"
                                  "border : none;"
                                  "border-bottom: 2px solid #CFE3C9;");
}

void Login::onEmailBtnClicked()
{
    ui->emailWidget->show();
    ui->passwordWidget->hide();

    ui->emailBtn->setStyleSheet("font-size : 20px;"
                                  "color : #4A7549;"
                                  "border : none;"
                                  "font-weight:bold;"
                                  "border-bottom: 6px solid #4A7549;");

    ui->passwordBtn->setStyleSheet("font-size : 20px;"
                                   "color : #222222;"
                                   "border : none;"
                                   "border-bottom: 2px solid #CFE3C9;");
}

void Login::onEmailNumTextChanged()
{
    if(ui->emailNum->hasAcceptableInput())
    {
        ui->authcodeBtn->setEnabled(true);
        ui->authcodeBtn->setStyleSheet("#authcodeBtn{color:#3B6939;"
                                       "background-color:#BCF0B4;"
                                       "font-size:14px;"
                                       "font-weight:bold;"
                                       "border:none;"
                                       "border-radius:14px;}"
                                       "#authcodeBtn:hover{background-color:#B0E3A9;}"
                                       "#authcodeBtn:pressed{background-color:#ACCAA9;}"
                                       "#authcodeBtn:disabled{background-color:#E5EADF;color:#C8C8C8;}");
    }
    else
    {
        ui->authcodeBtn->setEnabled(false);
        ui->authcodeBtn->setStyleSheet("#authcodeBtn{color:#C8C8C8;"
                                       "background-color:#E5EADF;"
                                       "font-size:14px;"
                                       "border:none;"
                                       "border-radius:14px;}");
    }
}

void Login::onAuthcodeBtnClicked()
{
    //获取邮箱
    QString email = ui->emailNum->text();
    if(email.isEmpty())
        Toast::showMessage("邮箱不能为空!");
    else if(!ui->emailNum->hasAcceptableInput())
        Toast::showMessage("邮箱格式错误!");
    else{
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->getAuthCodeAsync(email);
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
    QString email = ui->emailNum->text();
    QString authcode = ui->authcode->text();
    if(email.isEmpty())
    {
        Toast::showMessage("邮箱不能为空!");
        return;
    }
    if(!ui->emailNum->hasAcceptableInput())
    {
        Toast::showMessage("邮箱格式错误!");
        return;
    }
    if(authcode.isEmpty())
    {
        Toast::showMessage("验证码不能为空!");
        return;
    }
    if(!ui->authcode->hasAcceptableInput())
    {
        Toast::showMessage("验证码格式错误!");
        return;
    }
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->loginWithEmailAsync(email,authcode,authCodeId);
}

void Login::onAuthCodeDone(const QString &authCodeId)
{
    this->authCodeId = authCodeId;
    LOG()<< "收到验证码，验证码id为："<< authCodeId;
}

void Login::onLoginWithEmailDone(bool isSuccess, const QString &reason)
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
                                   "border-radius : 36px;}"
                                   "#registerNow:hover{background-color : #538452;}"
                                   "#registerNow:pressed{background-color : #3F643F;}"
                                   "#registerNow:disabled{background-color : #E5EADF;color : #C8C8C8;}");

    ui->loginNow->setStyleSheet("#loginNow{"
                                "color : #222222;"
                                "border-radius : 36px;"
                                "border: 1px solid #DDDDDD;}"
                                "#loginNow:hover{background-color : #E5EADF;}"
                                "#loginNow:pressed{background-color : #D3D8CE;}");
    onEmailBtnClicked();
}

void Login::onLoginBtnClicked()
{
    ui->loginNow->setStyleSheet("#loginNow{"
                                   "color : #FFFFFF;"
                                   "background-color : #4A7549;"
                                   "border-radius : 36px;}"
                                   "#loginNow:hover{background-color : #538452;}"
                                   "#loginNow:pressed{background-color : #3F643F;}"
                                   "#loginNow:disabled{background-color : #E5EADF;color : #C8C8C8;}");

    ui->registerNow->setStyleSheet("#registerNow{"
                                "color : #222222;"
                                "border-radius : 36px;"
                                "border: 1px solid #DDDDDD;}"
                                "#registerNow:hover{background-color : #E5EADF;}"
                                "#registerNow:pressed{background-color : #D3D8CE;}");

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
