#include "modifymyselfdialog.h"
#include "ui_modifymyselfdialog.h"
#include "util.h"
#include "newpassworddialog.h"
#include "model/datacenter.h"

ModifyMyselfDialog::ModifyMyselfDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ModifyMyselfDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    ui->passwordWidget->hide();

    //加载用户电话号码和昵称
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    ui->phoneNumberLabel->setText(hidePhoneNumber(myselfInfo->phoneNum));
    ui->nicknameEdit->setText(myselfInfo->nickname);

    connect(ui->submitBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::onSubmitBtnClicked);
    connect(ui->cancelBtn,&QPushButton::clicked,this,&QDialog::close);
    connect(ui->passwordBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::showPasswordDlg);
    connect(ui->changePasswordBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::showPasswordDlg);
}

ModifyMyselfDialog::~ModifyMyselfDialog()
{
    delete ui;
}

void ModifyMyselfDialog::onSubmitBtnClicked()
{
    auto dataCenter = model::DataCenter::getInstance();
    if(!newPassword.isEmpty())
    {
        dataCenter->setPasswordAsync(newPassword);
    }

    //trimmed():去除头尾空白字符
    QString nickname = ui->nicknameEdit->text().trimmed();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->nickname != nickname)
    {
        dataCenter->setNicknameAsync(nickname);
    }
    close();
}

void ModifyMyselfDialog::showPasswordDlg()
{
    NewPasswordDialog* dialog =new NewPasswordDialog();
    dialog->exec();
    //取完值就交还所有权：取消按钮的事件还没走完，同步 delete 会踩到自己
    QString password = dialog->getPassword();
    dialog->deleteLater();

    //用户如果点击取消,此时password未被设置就是空的
    if(password.isEmpty())
    {
        LOG() << "取消密码设置";
        return;
    }

    //显示密码已设置
    newPassword = password;
    LOG() << "新密码已设置";
    ui->passwordBtn->hide();
    ui->passwordWidget->show();
}
