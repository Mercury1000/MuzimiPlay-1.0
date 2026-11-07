#include "checktable.h"
#include "ui_checktable.h"
#include "util.h"
#include "toast.h"
#include "checktableitem.h"
#include "model/datacenter.h"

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
    ui->videoStatus->setCurrentIndex(0);

    paginator= new Paginator(0,ui->PaginatorArea);
    paginator->move(0,15);
    paginator->show();

    //给用户编辑框添加限制
    QRegularExpression regExp("^[0-9a-f]{4}-[0-9a-f]{8}-[0-9a-f]{4}$");
    QValidator * validator = new QRegularExpressionValidator(regExp,this);
    //把正则校验器设置到编辑框
    ui->userIdEdit->setValidator(validator);

    auto dataCenter = model::DataCenter::getInstance();
    connect(ui->resetBtn,&QPushButton::clicked,this,&CheckTable::onResetBtnClicked);
    connect(ui->queryBtn,&QPushButton::clicked,this,&CheckTable::onQueryBtnClicked);
    connect(dataCenter,&model::DataCenter::getUserVideoListDone,this,&CheckTable::updateCheckTable);
    connect(dataCenter,&model::DataCenter::getStatusVideoListDone,this,[=](){updateCheckTable("","checkPage");});
}

CheckTable::~CheckTable()
{
    delete ui;
}

void CheckTable::updateCheckTable(const QString &userId, const QString &whichPage)
{
    if("checkPage"!=whichPage)
        return;

    //清空界面视频
    QLayoutItem* videoItem = nullptr;
    while((videoItem = ui->layout->takeAt(0))!=nullptr)
    {
        delete videoItem->widget();
        delete videoItem;
    }

    auto dataCenter = model::DataCenter::getInstance();
    auto checkVideoList = dataCenter->getCheckVideoListPtr();
    if(nullptr == checkVideoList)
        return;

    //获取第一页视频，需要重新计算分页器页数
    int totalCount = checkVideoList->getVideoTotalCount();
    int videoCountOfPage = model::VideoList::PAGE_COUNT;
    if(1 == page)
    {
        resetPaginator((totalCount+videoCountOfPage-1)/videoCountOfPage);
    }

    auto videoList = checkVideoList->videoInfos;
    for(int i = 0;i<checkVideoList->getVideoCount();++i)
    {
        CheckTableItem* tableItem = new CheckTableItem(videoList[i], this);
        ui->layout->addWidget(tableItem);
    }
}

void CheckTable::getVideoList(int page)
{
    this->page = page;

    //每次都清空dataCenter保存的数据，因为审核页使用分页器只需缓存一页视频
    auto dataCenter = model::DataCenter::getInstance();
    auto checkVideoList = dataCenter->getCheckVideoListPtr();
    checkVideoList->videoInfos.clear();
    //如果用户id不为空，优先按照id获取视频列表;为空则按视频状态获取视频列表
    QString userId = ui->userIdEdit->text();
    if(!userId.isEmpty()){
        //获取指定用户视频列表
        dataCenter->getUserVideoListAsync(userId,page,"checkPage");
    }else{
        //获取状态视频列表
        int videoStatus = ui->videoStatus->currentIndex();
        dataCenter->getStatusVideoListAsync(videoStatus,page);
    }
}

void CheckTable::resetPaginator(int pageCount)
{
    //总页数发生变化后，分页器显示的页数需要更新
    if(paginator)
        delete paginator;
    paginator = new Paginator(pageCount,ui->PaginatorArea);
    paginator->move(0,15);
    paginator->show();
    connect(paginator,&Paginator::pageSwitched,this,[=](int pageNum){
        getVideoList(pageNum);
    });
}

void CheckTable::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    onResetBtnClicked();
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
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo&&myselfInfo->isBanned()){
        Toast::showMessage("您的账号为禁用状态，无法进行此操作");
    }else{
        getVideoList(1);
    }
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
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo&&myselfInfo->isBanned()){
        Toast::showMessage("您的账号为禁用状态，无法进行此操作");
    }else{
        getVideoList(1);
    }
}
