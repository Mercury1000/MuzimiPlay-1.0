#include "modifymyselfdialog.h"
#include "ui_modifymyselfdialog.h"
#include "util.h"
#include "newpassworddialog.h"
ModifyMyselfDialog::ModifyMyselfDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ModifyMyselfDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    ui->passwordWidget->hide();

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
    LOG() << "提交";
}

void ModifyMyselfDialog::showPasswordDlg()
{
    NewPasswordDialog* dialog =new NewPasswordDialog();
    dialog->exec();

    //用户如果点击取消,此时password未被设置就是空的
    const QString& password = dialog->getPassword();
    if(password.isEmpty())
    {
        LOG() << "取消密码设置";
        dialog->deleteLater();
        return;
    }

    //显示密码已设置
    LOG() << "新密码已设置";
    ui->passwordBtn->hide();
    ui->passwordWidget->show();
    dialog->deleteLater();
}
