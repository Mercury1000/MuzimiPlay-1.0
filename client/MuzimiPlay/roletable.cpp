#include "roletable.h"
#include "ui_roletable.h"
#include "util.h"
#include "roletableitem.h"
#include "edituserdialog.h"
#include "toast.h"
#include "model/datacenter.h"
#include <QHBoxLayout>

RoleTable::RoleTable(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::RoleTable)
{
    ui->setupUi(this);

    ui->layout->setAlignment(Qt::AlignTop);

    ui->userStatus->addItem("全部分类");
    ui->userStatus->addItem("启用");
    ui->userStatus->addItem("禁用");
    ui->userStatus->setCurrentIndex(0);

    //邮箱正则
    QRegularExpression regExp(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
    QValidator* validator = new QRegularExpressionValidator(regExp,this);
    ui->email->setValidator(validator);

    initStyle();
    connect(ui->resetBtn,&QPushButton::clicked,this,&RoleTable::onResetBtnClicked);
    connect(ui->queryBtn,&QPushButton::clicked,this,&RoleTable::onQueryBtnClicked);
    connect(ui->insertBtn,&QPushButton::clicked,this,&RoleTable::onInsertBtnClicked);
    //按邮箱获取管理员信息完成
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::getAdminInfoByEmailDone,this,&RoleTable::updateAdminListUI);
    //按状态获取管理员列表完成
    connect(dataCenter,&model::DataCenter::getAdminListByStatusDone,this,&RoleTable::updateAdminListUI);
    connect(dataCenter,&model::DataCenter::getAdminInfoByEmailFailed,this,[=](){
        auto adminList = dataCenter->getAdminList();
        adminList->clearAdminList();
        updateAdminListUI();
        Toast::showMessage("查询失败或邮箱不存在");
    });
    connect(dataCenter,&model::DataCenter::getAdminListByStatusFailed,this,[=](){
        Toast::showMessage("管理员列表查询失败");
    });
    //新增管理员成功
    connect(dataCenter,&model::DataCenter::newAdminDone,this,[=]{ getAdminList(1);});
    //删除管理员成功
    connect(dataCenter,&model::DataCenter::delAdminDone,this,[=]{ getAdminList(1);});
}

RoleTable::~RoleTable()
{
    delete ui;
}

void RoleTable::initStyle()
{
    styleSheet.insert("选中","QPushButton{background-color:#4A7549;"
                              "border-radius:6px;"
                              "font-family:微软雅黑;"
                              "font-size:14px;"
                              "color:#FFFFFF;}"
                              "QPushButton:hover{background-color:#538452;}"
                              "QPushButton:pressed{background-color:#3F643F;}");

    styleSheet.insert("未选中","QPushButton{background:#FFFFFF;"
                                "border-radius:6px;"
                                "border:1px solid #DDDDDD;"
                                "font-family:微软雅黑;"
                                "font-size:14px;"
                                "color:#222222;}"
                                "QPushButton:hover{background-color:#E5EADF;}"
                                "QPushButton:pressed{background-color:#D3D8CE;}");
}

void RoleTable::getAdminList(int page)
{
    this->page = page;

    auto dataCenter = model::DataCenter::getInstance();
    //先清空上一次的管理员列表
    auto adminList = dataCenter->getAdminList();
    adminList->adminList.clear();

    //优先按邮箱查询
    QString email = ui->email->text();
    if(!email.isEmpty()){
        if(!ui->email->hasAcceptableInput()){
            Toast::showMessage("邮箱输入格式有误，请重新输入");
            return;
        }
        dataCenter->getAdminInfoByEmailAsync(email);
    }else{
        //通过状态获取管理员信息
        model::UserStatus userStatus = static_cast<model::UserStatus>(ui->userStatus->currentIndex());
        dataCenter->getAdminListByStatusAsync(page, userStatus);
    }
}

void RoleTable::updateAdminListUI()
{
    //清空旧的管理员条目
    QLayoutItem* item = nullptr;
    while((item = ui->layout->takeAt(0)) != nullptr){
        delete item->widget();
        delete item;
    }

    auto dataCenter = model::DataCenter::getInstance();
    auto adminInfoList = dataCenter->getAdminList();
    if(nullptr == adminInfoList){
        return;
    }

    //管理员信息显示到界面
    auto adminList = adminInfoList->adminList;
    int adminCountOfPage = model::AdminList::PAGE_COUNT;
    //重新获取列表后总页数可能变化，第一页时重建分页器
    if(1 == page){
        resetPaginator((adminInfoList->totalCount + adminCountOfPage - 1)/adminCountOfPage);
    }

    int seqNum = (page - 1) * adminCountOfPage + 1;
    for(int i = 0; i < adminList.size(); i++){
        RoleTableItem* roleItem = new RoleTableItem(this, adminList[i], seqNum++);
        ui->layout->addWidget(roleItem);
    }
    //行靠顶排列：剩余空间收进底部弹簧，避免行少时被布局居中撑出大空隙
    ui->layout->addStretch(1);
}

void RoleTable::resetPaginator(int pageCount)
{
    if(paginator){
        delete paginator;
    }

    paginator = new Paginator(pageCount, ui->PaginatorArea);
    //布局垂直居中摆放，杜绝手动坐标越界裁切
    if(!ui->PaginatorArea->layout())
    {
        auto* paginatorLayout = new QHBoxLayout(ui->PaginatorArea);
        paginatorLayout->setContentsMargins(0,0,0,0);
        paginatorLayout->setAlignment(Qt::AlignVCenter);
    }
    ui->PaginatorArea->layout()->addWidget(paginator);
    paginator->show();

    connect(paginator,&Paginator::pageSwitched,this,[=](int pageNum){
        getAdminList(pageNum);
    });
}

void RoleTable::onInsertBtnClicked()
{
    model::AdminInfo adminInfo;
    EditUserDialog* dialog = new EditUserDialog(this,"新增后台用户",adminInfo);
    dialog->exec();
    if(dialog->getCommitResult()){
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->newAdminAsync(adminInfo);
    }
    dialog->deleteLater();
}

void RoleTable::onResetBtnClicked()
{
    ui->resetBtn->setStyleSheet(styleSheet["选中"]);
    ui->queryBtn->setStyleSheet(styleSheet["未选中"]);
    ui->userStatus->setCurrentIndex(0);
    ui->email->clear();

    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->isBanned()){
        Toast::showMessage("您已被禁用，无法进行操作");
    }else{
        getAdminList(1);
    }
}

void RoleTable::onQueryBtnClicked()
{
    ui->queryBtn->setStyleSheet(styleSheet["选中"]);
    ui->resetBtn->setStyleSheet(styleSheet["未选中"]);

    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo->isBanned()){
        Toast::showMessage("您已被禁用，无法进行操作");
    }else{
        getAdminList(1);
    }
}
