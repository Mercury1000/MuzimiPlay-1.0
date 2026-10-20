#include "login.h"
#include "ui_login.h"
#include <QRegularExpressionValidator>
#include <QGraphicsDropShadowEffect>
#include "util.h"

Login::Login(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Login)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_ShowModal,true);
    setAttribute(Qt::WA_DeleteOnClose);

    //添加阴影效果
    QGraphicsDropShadowEffect* dropshadow = new QGraphicsDropShadowEffect(this);
    dropshadow->setColor(Qt::black);
    dropshadow->setOffset(0,0);
    dropshadow->setBlurRadius(5);
    ui->loginBg->setGraphicsEffect(dropshadow);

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
    connect(ui->phoneNum,&QLineEdit::textChanged,this,&Login::onPhoneNumTextChanged);
}

Login::~Login()
{
    delete ui;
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
    LOG()<<"获取验证码";
}
