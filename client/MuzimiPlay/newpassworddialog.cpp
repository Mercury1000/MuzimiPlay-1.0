#include "newpassworddialog.h"
#include "ui_newpassworddialog.h"
#include "muzimiplayer.h"

NewPasswordDialog::NewPasswordDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::NewPasswordDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);

    connect(ui->cancelBtn,&QPushButton::clicked,this,&QDialog::close);
    connect(ui->submitBtn,&QPushButton::clicked,this,&NewPasswordDialog::onSubmitBtnClicked);
    connect(ui->passwordEdit1,&QLineEdit::editingFinished,this,&NewPasswordDialog::onEditingFinished);
    connect(ui->passwordEdit2,&QLineEdit::editingFinished,this,&NewPasswordDialog::onEditingFinished);

    MuzimiPlayer* player = MuzimiPlayer::getInstance();
    QPoint point = player->mapToGlobal(QPoint(0,0));
    point.setX(point.x() + (player->width()-width())/2);
    point.setY(point.y() + (player->height()-height())/2);
    move(point);
}

NewPasswordDialog::~NewPasswordDialog()
{
    delete ui;
}

const QString& NewPasswordDialog::getPassword() const
{
    return passwd;
}

void NewPasswordDialog::onSubmitBtnClicked()
{
    if(!checkPasswordEdit())
        return;
    //保存密码
    passwd = ui->passwordEdit1->text();
    close();
}

QString NewPasswordDialog::passwordValid(const QString &passwd)
{
    //1.验证密码长度：8~16
    if(passwd.length()<8)
        return QString("密码长度不能小于8位");
    if(passwd.length()>16)
        return QString("密码长度不能大于16位");

    //2.验证字符种类是否满足:大小写字母、数字、标点符号
    //  同时统计出字符种类
    enum CharType{
        Upper,
        Lower,
        Digit,
        Punct
    };
    QMap<CharType,int> charTypeMap;
    for(int i=0;i<passwd.length();i++)
    {
        QChar ch =passwd[i];
        if(ch.isDigit())
        {
            charTypeMap[Digit]=1;
        }
        else if(ch.isLower())
        {
            charTypeMap[Lower]=1;
        }
        else if(ch.isUpper())
        {
            charTypeMap[Upper]=1;
        }
        else if(ch.isPunct())
        {
            charTypeMap[Punct]=1;
        }
        else {return QString("密码包含非法字符:")+ch;}
    }
    int count=0;
    for(auto it=charTypeMap.begin();it!=charTypeMap.end();it++)
    {
        count+=it.value();
    }
    if(count<2)
        return QString("密码中至少包含两种字符类型");

    return QString();
}

void NewPasswordDialog::onEditingFinished()
{
    checkPasswordEdit();
}

bool NewPasswordDialog::checkPasswordEdit()
{
    //1.检测 1和 2是否为空
    if(ui->passwordEdit1->text().isEmpty()||ui->passwordEdit2->text().isEmpty())
    {
        ui->messageLabel->setText("密码不能为空");
        return false;
    }
    //2.检测密码是否符合条件
    QString message = passwordValid(ui->passwordEdit1->text());
    if(!message.isEmpty())
    {
        ui->messageLabel->setText(message);
        return false;
    }
    message = passwordValid(ui->passwordEdit2->text());
    if(!message.isEmpty())
    {
        ui->messageLabel->setText(message);
        return false;
    }
    //3.检测1和2是否一致
    if(ui->passwordEdit1->text()!=ui->passwordEdit2->text())
    {
        ui->messageLabel->setText("两次密码输入不一致");
        return false;
    }
    ui->messageLabel->clear();
    return true;
}
