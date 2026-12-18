#include "adminwidget.h"
#include "ui_adminwidget.h"

AdminWidget::AdminWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AdminWidget)
{
    ui->setupUi(this);
    ui->roleTable->hide();

    connect(ui->checkBtn,&QPushButton::clicked,this,&AdminWidget::onCheckBtnClicked);
    connect(ui->roleBtn,&QPushButton::clicked,this,&AdminWidget::onRoleBtnClicked);
}

AdminWidget::~AdminWidget()
{
    delete ui;
}

void AdminWidget::onCheckBtnClicked()
{
    ui->checkTable->show();
    ui->roleTable->hide();

    ui->checkBtn->setStyleSheet(checkedStyle);
    ui->roleBtn->setStyleSheet(unCheckedStyle);
}

void AdminWidget::onRoleBtnClicked()
{
    ui->roleTable->show();
    ui->checkTable->hide();

    ui->roleBtn->setStyleSheet(checkedStyle);
    ui->checkBtn->setStyleSheet(unCheckedStyle);
}
