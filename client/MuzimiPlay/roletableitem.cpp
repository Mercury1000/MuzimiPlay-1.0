#include "roletableitem.h"
#include "ui_roletableitem.h"
#include "edituserdialog.h"
RoleTableItem::RoleTableItem(QWidget *parent,int seqNum)
    : QWidget(parent)
    , ui(new Ui::RoleTableItem)
{
    ui->setupUi(this);
    updateUI(seqNum);
    connect(ui->editBtn,&QPushButton::clicked,this,&RoleTableItem::onEditBtnClicked);
}


RoleTableItem::~RoleTableItem()
{
    delete ui;
}

void RoleTableItem::updateUI(int seqNum)
{
    ui->idLabel->setText(QString::number(seqNum));
}

void RoleTableItem::onEditBtnClicked()
{
    EditUserDialog* dialog = new EditUserDialog(this,"编辑后台用户");
    dialog->exec();
    dialog->deleteLater();
}
