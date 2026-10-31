#include "homepagewidget.h"
#include "ui_homepagewidget.h"
#include <QVBoxLayout>
#include <QScrollBar>
#include "util.h"
#include "videobox.h"
#include "ripplepushbutton.h"
#include "model/datacenter.h"

HomePageWidget::HomePageWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HomePageWidget)
{
    ui->setupUi(this);
    initKindsAndTags();
    initRefreshAndTopBtns();
    connectSignalAndSlot();
    initVideos();
}

HomePageWidget::~HomePageWidget()
{
    delete ui;
}

void HomePageWidget::initKindsAndTags()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto KindAndTagPtr = dataCenter->getKindAndTagPtr();
    // 创建分类
    QList<QString> kinds = KindAndTagPtr->getAllKinds();
    // 创建分类按钮
    for (auto &kind : kinds){
        QPushButton *kindBtn = buildSelectBtn(ui->classifys, "#424940", kind);
        ui->classifyHLayout->addWidget(kindBtn);
        // 给分类按钮绑定槽函数：按钮点击后修改按钮上颜色
        connect(kindBtn, &QPushButton::clicked, this, [=]()
                {
                    onKindBtnClicked(kindBtn);
                });
    }

    // 分类和该分类下所有标签映射
    auto tags = KindAndTagPtr->getTagsByKind(kinds[0]);
    //设置标签
    resetTags(tags);
}

void HomePageWidget::initRefreshAndTopBtns()
{
    QWidget* btnBox =new QWidget(this);
    btnBox->setFixedSize(60,130);
    btnBox->move(1278,618);
    btnBox->setStyleSheet("QPushButton{"
                          "border-radius:20px;"
                          "background-color:#bcf0b4;}"
                          "QPushButton:hover{"
                          "background-color:#b0e3a9;}"
                          "QPushButton:pressed{"
                          "background-color:#accaa9;}");

    QVBoxLayout* layout  = new QVBoxLayout(btnBox);
    btnBox->setLayout(layout);

    RipplePushButton* refreshBtn =new RipplePushButton(btnBox);
    refreshBtn->setFixedSize(60,60);
    refreshBtn->setStyleSheet("border:none;"
                              "icon:url(:/images/homePage/refresh.png);"
                              "icon-size:18px 18px;");
    layout->addWidget(refreshBtn);

    RipplePushButton* topBtn =new RipplePushButton(btnBox);
    topBtn->setFixedSize(60,60);
    topBtn->setStyleSheet("border:none;"
                          "icon:url(:/images/homePage/top.png);"
                          "icon-size:20px 20px;");
    layout->addWidget(topBtn);

    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(10);

    connect(refreshBtn,&QPushButton::clicked,this,&HomePageWidget::onRefreshBtnClicked);
    connect(topBtn,&QPushButton::clicked,this,&HomePageWidget::onTopBtnClicked);
}

void HomePageWidget::initVideos()
{
    ui->videoGLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    ui->videoScroll->verticalScrollBar()->setValue(0);
    //初始情况下，应该从服务器获取所有视频列表中第一页的视频，默认获取20条
    auto dataCenter = model::DataCenter::getInstance();
    videoListStyle = VideoListStyle::AllStyle;
    dataCenter->getAllVideoListAsync();
}

void HomePageWidget::connectSignalAndSlot()
{
    connect(ui->search,&SearchLineEdit::searchVideos,this,&HomePageWidget::onSearchVideos);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::getAllVideoListDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListInKindDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListInTagDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListSearchTextDone,this,&HomePageWidget::updateVideoList);
    connect(ui->videoScroll->verticalScrollBar(),&QScrollBar::valueChanged,this,&HomePageWidget::onScrollBarValueChanged);
}

QPushButton* HomePageWidget::buildSelectBtn(QWidget *parent, const QString &color, const QString &text)
{
    QPushButton* btn = new QPushButton(text, parent);
    btn->setMinimumHeight(26);
    btn->setFixedWidth(text.size()*16+18+18);
    btn->setStyleSheet("color:" + color);
    return btn;
}

void HomePageWidget::resetTags(const QList<QString> &tags)
{
    // 创建标签按钮
    for (auto &tag : tags){
        QPushButton *tagBtn = buildSelectBtn(ui->labels, "#424940", tag);
        ui->labelHLayout->addWidget(tagBtn);
        // 给分类按钮绑定槽函数：按钮点击后修改按钮上颜色
        connect(tagBtn, &QPushButton::clicked, this, [=]()
                {
                    onTagBtnClicked(tagBtn);
                });
    }
}

void HomePageWidget::clearLayoutVideos()
{
    //清空界面的视频列表
    QLayoutItem* videoItem = nullptr;
    while((videoItem = ui->videoGLayout->takeAt(0))!=nullptr)
    {
        delete videoItem->widget();
        delete videoItem;
    }
    //注意还要清空DataCenter保存的旧数据
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->getVideoListPtr()->clearVideoList();
    //视频清空后，滚动条恢复到最上方
    ui->videoScroll->verticalScrollBar()->setValue(0);
}

void HomePageWidget::onKindBtnClicked(QPushButton *clickedKindBtn)
{
    const QString Kind = clickedKindBtn->text();
    if(Kind == curKind)
    {
        return;
    }
    curKind = Kind;
    curTag.clear();
    //设置当前选中分类按钮高亮
    clickedKindBtn->setStyleSheet("background-color:#bcf0b4;"
                           "color:#3b6939;");
    //清除其他分类按钮高亮
    //获取classifys中类型为QPushButton *的孩子
    auto kindBtns = ui->classifys->findChildren<QPushButton *>();
    for(auto& kindBtn:kindBtns)
    {
        if(kindBtn!=clickedKindBtn)
        kindBtn->setStyleSheet("color: #424940");
    }
    //先清除标签布局器中之前分类所对应的所有标签
    auto tagBtns = ui->labels->findChildren<QPushButton*>();
    for(auto& tagBtn:tagBtns)
    {
        ui->labelHLayout->removeWidget(tagBtn);
        delete tagBtn;
    }
    //重新显示当前分类对应的标签
    auto dataCenter =model::DataCenter::getInstance();
    auto KindAndTagPtr = dataCenter->getKindAndTagPtr();
    resetTags(KindAndTagPtr->getTagsByKind(Kind));

    //界面上可能已有其他条件下的视频，先进行清空
    clearLayoutVideos();
    //从服务器获取该分类的所有视频，此时与标签无关
    videoListStyle = VideoListStyle::KindStyle;
    dataCenter->getAllVideoListInKindAsync(KindAndTagPtr->getKindID(Kind));
}

void HomePageWidget::onTagBtnClicked(QPushButton *clickedTagBtn)
{
    const QString Tag = clickedTagBtn->text();
    if(Tag == curTag )
        return;
    curTag = Tag;
    //设置当前选中标签按钮高亮
    clickedTagBtn->setStyleSheet("background-color:#bcf0b4;"
                          "color:#3b6939;");
    //清除其他标签按钮高亮
    auto tagBtns = ui->labels->findChildren<QPushButton *>();
    for(auto& tagBtn:tagBtns)
    {
        if(tagBtn!=clickedTagBtn)
            tagBtn->setStyleSheet("color: #424940");
    }
    //清除已有视频列表
    clearLayoutVideos();

    //从服务器获取该标签下所有视频
    auto dataCenter =model::DataCenter::getInstance();
    auto KindAndTagPtr = dataCenter->getKindAndTagPtr();
    auto kinds = KindAndTagPtr->getAllKinds();
    if(curKind.isEmpty())
    {
        curKind = kinds[0];
    }
    videoListStyle = VideoListStyle::TagStyle;
    dataCenter->getAllVideoListInTagAsync(KindAndTagPtr->getTagID(curKind,Tag));
}

void HomePageWidget::onRefreshBtnClicked()
{
    clearLayoutVideos();
    //重新发送获取视频请求
    auto dataCenter = model::DataCenter::getInstance();
    auto kindAndTagPtr = dataCenter->getKindAndTagPtr();
    switch(videoListStyle)
    {
    case VideoListStyle::AllStyle:
        dataCenter->getAllVideoListAsync();
        break;
    case VideoListStyle::KindStyle:
        dataCenter->getAllVideoListInKindAsync(kindAndTagPtr->getKindID(curKind));
        break;
    case VideoListStyle::TagStyle:
        dataCenter->getAllVideoListInTagAsync(kindAndTagPtr->getTagID(curKind,curTag));
        break;
    case VideoListStyle::SearchStyle:
        dataCenter->getAllVideoListSearchTextAsync(ui->search->text());
        break;
    default:
        LOG() << "暂不支持的视频列表";
        break;
    }
}

void HomePageWidget::onTopBtnClicked()
{
    ui->videoScroll->verticalScrollBar()->setValue(0);
}

void HomePageWidget::updateVideoList()
{
    // 获取视频列表
    auto dataCenter = model::DataCenter::getInstance();
    auto videoList = dataCenter->getVideoListPtr()->getVideoList();
    LOG() << "服务器获取的视频个数为：" << videoList.size();
    for(int i = ui->videoGLayout->count();i<videoList.size();i++)
    {
        VideoBox* videoBox = new VideoBox(videoList[i]);
        ui->videoGLayout->addWidget(videoBox,i/4,i%4);
    }
    LOG() << "添加到layout的视频个数为：" << ui->videoGLayout->count();
}

void HomePageWidget::onSearchVideos(const QString &searchText)
{
    //清空界面视频列表
    clearLayoutVideos();
    //从服务器获取搜索视频
    auto dataCenter = model::DataCenter::getInstance();
    videoListStyle = VideoListStyle::SearchStyle;
    dataCenter->getAllVideoListSearchTextAsync(searchText);
}

void HomePageWidget::onScrollBarValueChanged(int value)
{
    auto dataCenter = model::DataCenter::getInstance();
    // 如果所有视频都已经获取完了，就不用再获取下一页了
    auto videoListPtr = dataCenter->getVideoListPtr();
    if(videoListPtr->getVideoTotalCount() == videoListPtr->getVideoCount())
        return;

    // 当垂直滚动条划到最下面时，自动获取下一页视频
    auto kindAndTagPtr = dataCenter->getKindAndTagPtr();
    if(value == ui->videoScroll->verticalScrollBar()->maximum())
    {
        switch(videoListStyle)
        {
        case VideoListStyle::AllStyle:
            dataCenter->getAllVideoListAsync();
            break;
        case VideoListStyle::KindStyle:
            dataCenter->getAllVideoListInKindAsync(kindAndTagPtr->getKindID(curKind));
            break;
        case VideoListStyle::TagStyle:
            dataCenter->getAllVideoListInTagAsync(kindAndTagPtr->getTagID(curKind,curTag));
            break;
        case VideoListStyle::SearchStyle:
            dataCenter->getAllVideoListSearchTextAsync(ui->search->text());
            break;
        default:
            LOG() << "暂不支持的视频列表";
            break;
        }
    }
}

