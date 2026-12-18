#include "modifymyselfdialog.h"
#include "ui_modifymyselfdialog.h"
#include "util.h"
#include "newpassworddialog.h"
#include "model/datacenter.h"
#include "muzimiplayer.h"
#include "toast.h"

ModifyMyselfDialog::ModifyMyselfDialog(bool isModifyPassword, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ModifyMyselfDialog)
{
    ui->setupUi(this);
    setWindowFlag(Qt::FramelessWindowHint);
    //本次登录已经设置过密码时，直接展示已设置状态，想再改点右侧图标
    if(isModifyPassword)
    {
        ui->passwordBtn->hide();
        ui->passwordWidget->show();
    }
    else
    {
        ui->passwordBtn->show();
        ui->passwordWidget->hide();
    }

    //加载用户邮箱和昵称
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo != nullptr)
    {
        ui->emailNumberLabel->setText(hideEmail(myselfInfo->email));
        ui->nicknameEdit->setText(myselfInfo->nickname);
    }
    ui->nicknameEdit->setMaxLength(16);

    connect(ui->submitBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::onSubmitBtnClicked);
    connect(ui->cancelBtn,&QPushButton::clicked,this,&QDialog::close);
    connect(ui->passwordBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::showPasswordDlg);
    connect(ui->changePasswordBtn,&QPushButton::clicked,this,&ModifyMyselfDialog::showPasswordDlg);
    connect(dataCenter, &model::DataCenter::setNicknameFailed, this, [this](const QString& reason){
        Toast::showMessage(reason);
    });

    MuzimiPlayer* player = MuzimiPlayer::getInstance();
    QPoint point = player->mapToGlobal(QPoint(0,0));
    point.setX(point.x() + (player->width()-width())/2);
    point.setY(point.y() + (player->height()-height())/2);
    move(point);
}

ModifyMyselfDialog::~ModifyMyselfDialog()
{
    delete ui;
}

void ModifyMyselfDialog::onSubmitBtnClicked()
{
    //trimmed():去除头尾空白字符
    QString nickname = ui->nicknameEdit->text().trimmed();
    if(nickname.size() > 16)
    {
        Toast::showMessage("昵称最多16个汉字!!!");
        return;
    }

    auto dataCenter = model::DataCenter::getInstance();
    if(!newPassword.isEmpty())
    {
        dataCenter->setPasswordAsync(newPassword);
    }

    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo != nullptr && myselfInfo->nickname != nickname)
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
