#include "roletableitem.h"
#include "ui_roletableitem.h"
#include "edituserdialog.h"
#include "model/datacenter.h"
#include "toast.h"
RoleTableItem::RoleTableItem(QWidget *parent, const model::AdminInfo &adminInfo, int seqNum)
    : QWidget(parent)
    , ui(new Ui::RoleTableItem)
    , adminInfo(adminInfo)
{
    ui->setupUi(this);

    //初始化样式表
    initStyleSheet();
    //更新界面数据
    updateUI(seqNum);

    connect(ui->editBtn,&QPushButton::clicked,this,&RoleTableItem::onEditBtnClicked);
    connect(ui->statusButton,&QPushButton::clicked,this,&RoleTableItem::onStatusBtnClicked);
    connect(ui->delBtn,&QPushButton::clicked,this,&RoleTableItem::onDelBtnClicked);
    //编辑管理员成功，刷新当前条目
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::editAdminDone,this,[=]{
        dataCenter->getAdminList()->updateNickname(this->adminInfo.userId, this->adminInfo.nickName);
        updateUI(0);
    });
    connect(dataCenter,&model::DataCenter::setAdminStatusDone,this,[=]{
        statusChangePending = false;
    });
    connect(dataCenter,&model::DataCenter::setAdminStatusFailed,this,[=]{
        if(!statusChangePending)
            return;
        statusChangePending = false;
        this->adminInfo.userStatus = previousUserStatus;
        ui->statusButton->setText(model::Enabled == this->adminInfo.userStatus ? "禁用" : "启用");
        ui->statusButton->setStyleSheet(styleSheet[ui->statusButton->text()]);
        dataCenter->getAdminList()->setAdminStatus(this->adminInfo.userId, this->adminInfo.userStatus);
        Toast::showMessage("管理员状态设置失败");
    });
}


RoleTableItem::~RoleTableItem()
{
    delete ui;
}

void RoleTableItem::initStyleSheet()
{
    styleSheet.insert("启用","#statusButton{border:none;"
                              "background-color:#BCF0B4;"
                              "border-radius:17px;"
                              "padding:2px 10px;"
                              "font-size:14px;"
                              "color:#3B6939;}"
                              "#statusButton:hover{background-color:#B0E3A9;}"
                              "#statusButton:pressed{background-color:#ACCAA9;}"
                              "#statusButton:disabled{background-color:#E5EADF;color:#C8C8C8;}");

    styleSheet.insert("禁用","#statusButton{border:none;"
                              "background-color:#FDECEA;"
                              "border-radius:17px;"
                              "padding:2px 10px;"
                              "font-size:14px;"
                              "color:#D9534F;}"
                              "#statusButton:hover{border:1px solid #D9534F;}"
                              "#statusButton:pressed{background-color:#D9534F;color:#FFFFFF;}"
                              "#statusButton:disabled{background-color:#E5EADF;color:#C8C8C8;}");

    styleSheet.insert("--","border:none;"
                            "background-color:transparent;"
                            "border-radius:9px;"
                            "font-size:14px;"
                            "color:#C8C8C8;");
}

void RoleTableItem::updateUI(int seqNum)
{
    if(0 != seqNum){
        ui->idLabel->setText(QString::number(seqNum));   //序号
    }

    //用户角色
    if(model::Admin == adminInfo.roleType){
        ui->roleLabel->setText("平台管理员");
    }else if(model::SuperAdmin == adminInfo.roleType){
        ui->roleLabel->setText("超级管理员");

        //超级管理员没有编辑和删除操作，只保留一个禁用的按钮
        ui->delBtn->hide();
        ui->editBtn->move(1115, 25);
        ui->editBtn->setText("--");
        ui->editBtn->setStyleSheet(styleSheet["--"]);
        ui->editBtn->setEnabled(false);
        ui->statusButton->setEnabled(false);
    }

    ui->emailLabel->setText(adminInfo.email);      //邮箱
    ui->nameLabel->setText(adminInfo.nickName);    //用户昵称
    //状态按钮显示的是"可以执行的操作"
    if(model::Enabled == adminInfo.userStatus){
        ui->statusButton->setText("禁用");
    }else if(model::Disabled == adminInfo.userStatus){
        ui->statusButton->setText("启用");
    }
    ui->statusButton->setStyleSheet(styleSheet[ui->statusButton->text()]);
    ui->commentLabel->setText(adminInfo.remark);
}

void RoleTableItem::onEditBtnClicked()
{
    //提取当前管理员信息
    QString userRole = ui->roleLabel->text();
    if("超级管理员" == userRole){
        adminInfo.roleType = model::SuperAdmin;
    }else if("平台管理员" == userRole){
        adminInfo.roleType = model::Admin;
    }
    adminInfo.email = ui->emailLabel->text();
    adminInfo.nickName = ui->nameLabel->text();
    //状态按钮显示的是可执行的操作
    if("启用" == ui->statusButton->text()){
        adminInfo.userStatus = model::Disabled;
    }else{
        adminInfo.userStatus = model::Enabled;
    }
    adminInfo.remark = ui->commentLabel->text();

    EditUserDialog* dialog = new EditUserDialog(this,"编辑后台用户",adminInfo);
    //邮箱不允许编辑
    dialog->setEmailEditReadOnly(true);
    dialog->exec();
    if(dialog->getCommitResult()){
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->editAdminAsync(adminInfo);
    }
    dialog->deleteLater();
}

void RoleTableItem::onStatusBtnClicked()
{
    if(statusChangePending)
        return;

    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo&&myselfInfo->userId == adminInfo.userId)
    {
        Toast::showMessage("无法修改自己的状态");
        return;
    }

    QString status = ui->statusButton->text();
    previousUserStatus = adminInfo.userStatus;
    if("启用" == status){
        adminInfo.userStatus = model::UserStatus::Enabled;
        ui->statusButton->setText("禁用");
    }else{
        adminInfo.userStatus = model::UserStatus::Disabled;
        ui->statusButton->setText("启用");
    }
    ui->statusButton->setStyleSheet(styleSheet[ui->statusButton->text()]);
    dataCenter->getAdminList()->setAdminStatus(adminInfo.userId, adminInfo.userStatus);
    statusChangePending = true;
    dataCenter->setAdminStatusAsync(adminInfo);
}

void RoleTableItem::onDelBtnClicked()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo && myselfInfo->userId == adminInfo.userId){
        Toast::showMessage("无效操作");
        return;
    }
    if(model::SuperAdmin == adminInfo.roleType){
        Toast::showMessage("权限不足");
        return;
    }
    dataCenter->delAdminAsync(adminInfo.userId);
}
