#include "checktable.h"
#include "ui_checktable.h"
#include "util.h"
#include "checktableitem.h"

CheckTable::CheckTable(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CheckTable)
{
    ui->setupUi(this);

    ui->videoStatus->addItem("全部分类");
    ui->videoStatus->addItem("待审核");
    ui->videoStatus->addItem("审核通过");
    ui->videoStatus->addItem("审核驳回");
    ui->videoStatus->addItem("已下架");
    ui->videoStatus->addItem("转码中");
    ui->videoStatus->setCurrentIndex(0);

    paginator= new Paginator(10,ui->PaginatorArea);
    paginator->move(0,15);
    paginator->show();

    updateCheckTable();
    //给用户编辑框添加限制
    QRegularExpression regExp("^[0-9a-f]{4}-[0-9a-f]{8}-[0-9a-f]{4}$");
    QValidator * validator = new QRegularExpressionValidator(regExp,this);
    //把正则校验器设置到编辑框
    ui->userIdEdit->setValidator(validator);

    connect(ui->resetBtn,&QPushButton::clicked,this,&CheckTable::onResetBtnClicked);
    connect(ui->queryBtn,&QPushButton::clicked,this,&CheckTable::onQueryBtnClicked);
}

CheckTable::~CheckTable()
{
    delete ui;
}

void CheckTable::updateCheckTable()
{
    //添加CheckTableItem到Layout中

    for(int i=0;i<20;i++)
    {
        CheckTableItem* videoItem = new CheckTableItem(this);
        ui->layout->addWidget(videoItem);
    }
}

void CheckTable::onResetBtnClicked()
{
    ui->resetBtn->setStyleSheet("background-color:#4A7549;"
                                "border-radius:4px;"
                                "font-family:微软雅黑;"
                                "font-size:14px;"
                                "color:#FFFFFF;");

    ui->queryBtn->setStyleSheet("background:#FFFFFF;"
                                "border-radius:4px;"
                                "border:1px solid #DCDEE0;"
                                "font-family:微软雅黑;"
                                "font-size:14px;"
                                "color:#222222;");
    ui->videoStatus->setCurrentIndex(0);
    ui->userIdEdit->clear();
    LOG() << "重置按钮点击";
}

void CheckTable::onQueryBtnClicked()
{
    ui->queryBtn->setStyleSheet("background-color:#4A7549;"
                                "border-radius:4px;"
                                "font-family:微软雅黑;"
                                "font-size:14px;"
                                "color:#FFFFFF;");

    ui->resetBtn->setStyleSheet("background:#FFFFFF;"
                                "border-radius:4px;"
                                "border:1px solid #DCDEE0;"
                                "font-family:微软雅黑;"
                                "font-size:14px;"
                                "color:#222222;");
    LOG() << "查询按钮点击";
}
