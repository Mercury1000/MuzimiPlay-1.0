#include "homepagewidget.h"
#include "ui_homepagewidget.h"
#include <QVBoxLayout>
#include <QScrollBar>
#include <QSignalBlocker>
#include "util.h"
#include "videobox.h"
#include "toast.h"
#include "ripplepushbutton.h"
#include "model/datacenter.h"

namespace {
//B站客户端式频道页签：无底色文字 + 选中下划线指示
const char* KIND_NORMAL =
    "QPushButton{background:transparent;border:none;border-bottom:3px solid transparent;"
    "color:#666666;font-size:16px;padding:0 4px 5px 4px;}"
    "QPushButton:hover{color:#222222;}"
    "QPushButton:pressed{color:#222222;}";
const char* KIND_ACTIVE =
    "QPushButton{background:transparent;border:none;border-bottom:3px solid #4A7549;"
    "color:#4A7549;font-size:16px;font-weight:bold;padding:0 4px 5px 4px;}"
    "QPushButton:hover{color:#4A7549;}"
    "QPushButton:pressed{color:#3F643F;border-bottom-color:#3F643F;}";
//子分区标签：与分类页签同款（文字+下划线指示），仅字号/行高更小
const char* TAG_NORMAL =
    "QPushButton{background:transparent;border:none;border-bottom:3px solid transparent;"
    "color:#666666;font-size:14px;padding:0 4px 6px 4px;}"
    "QPushButton:hover{color:#222222;}"
    "QPushButton:pressed{color:#222222;}";
const char* TAG_ACTIVE =
    "QPushButton{background:transparent;border:none;border-bottom:3px solid #4A7549;"
    "color:#4A7549;font-size:14px;font-weight:bold;padding:0 4px 6px 4px;}"
    "QPushButton:hover{color:#4A7549;}"
    "QPushButton:pressed{color:#3F643F;border-bottom-color:#3F643F;}";
}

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
    // 分类栏最前面放首页按钮，默认选中，首页不显示标签
    homeBtn = buildSelectBtn(ui->classifys, "#424940", "首页");
    homeBtn->setFixedHeight(28);
    homeBtn->setStyleSheet(KIND_ACTIVE);
    ui->classifyHLayout->addWidget(homeBtn);
    connect(homeBtn, &QPushButton::clicked, this, &HomePageWidget::onHomeBtnClicked);
    //首页无标签：隐藏子页签但保留行位，卡片流位置与有标签时一致（不顶格）
    ui->labels->hide();
    ui->selectSearchBox->setFixedHeight(40);

    // 创建分类
    QList<QString> kinds = KindAndTagPtr->getAllKinds();
    // 创建分类按钮
    for (auto &kind : kinds){
        QPushButton *kindBtn = buildSelectBtn(ui->classifys, "#424940", kind);
        kindBtn->setFixedHeight(28);
        kindBtn->setStyleSheet(KIND_NORMAL);
        ui->classifyHLayout->addWidget(kindBtn);
        // 给分类按钮绑定槽函数：按钮点击后修改按钮上颜色
        connect(kindBtn, &QPushButton::clicked, this, [=]()
                {
                    onKindBtnClicked(kindBtn);
                });
    }
}

void HomePageWidget::initRefreshAndTopBtns()
{
    QWidget* btnBox =new QWidget(this);
    btnBox->setFixedSize(60,130);
    btnBox->move(1278,618);
    btnBox->setStyleSheet("QPushButton{"
                          "border-radius:30px;"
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
    //B站栅格节奏：横向 24、纵向 28，卡片流呼吸感
    ui->videoGLayout->setHorizontalSpacing(24);
    ui->videoGLayout->setVerticalSpacing(28);
    ui->videoScroll->verticalScrollBar()->setValue(0);
    //初始情况下，应该从服务器获取所有视频列表中第一页的视频，默认获取20条
    setVideoListStyle(VideoListStyle::AllStyle);
    requestVideoList();
}

void HomePageWidget::connectSignalAndSlot()
{
    connect(ui->search,&SearchLineEdit::searchVideos,this,&HomePageWidget::onSearchVideos);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::getAllVideoListDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListInKindDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListInTagDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getAllVideoListSearchTextDone,this,&HomePageWidget::updateVideoList);
    connect(dataCenter,&model::DataCenter::getVideoListFailed,this,[=](){
        loading = false;
        Toast::showMessage("视频列表加载失败");
    });
    connect(ui->videoScroll->verticalScrollBar(),&QScrollBar::valueChanged,this,&HomePageWidget::onScrollBarValueChanged);
}

void HomePageWidget::requestVideoList()
{
    if(loading)
        return;

    loading = true;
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
        loading = false;
        LOG() << "暂不支持的视频列表";
        break;
    }
}

QPushButton* HomePageWidget::buildSelectBtn(QWidget *parent, const QString &color, const QString &text)
{
    QPushButton* btn = new QPushButton(text, parent);
    //不锁宽度：按文字自然撑开，避免固定宽度裁字（显示不全的根因之一）
    btn->setStyleSheet("color:" + color);
    return btn;
}

void HomePageWidget::resetTags(const QList<QString> &tags)
{
    //有子分区标签时恢复子页签行（分类已上移顶栏，这里只留标签）
    ui->labels->show();
    ui->selectSearchBox->setFixedHeight(40);
    // 创建标签按钮
    for (auto &tag : tags){
        QPushButton *tagBtn = buildSelectBtn(ui->labels, "#424940", tag);
        tagBtn->setFixedHeight(32);
        tagBtn->setStyleSheet(TAG_NORMAL);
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
    //视频清空后，滚动条恢复到最上方，避免复位触发额外的加载请求
    QSignalBlocker blocker(ui->videoScroll->verticalScrollBar());
    ui->videoScroll->verticalScrollBar()->setValue(0);
}

void HomePageWidget::setVideoListStyle(VideoListStyle style)
{
    videoListStyle = style;
    emit searchStateChanged(style == VideoListStyle::SearchStyle);
}

void HomePageWidget::exitSearch()
{
    //已经在首页列表就不用重复刷新
    if(videoListStyle == VideoListStyle::AllStyle)
        return;

    //清掉搜索框内容，避免下次搜索带着旧关键词
    ui->search->clear();
    //搜索框失焦，交回分类页签的展开动效
    ui->search->clearFocus();
    onHomeBtnClicked();
}

void HomePageWidget::onHomeBtnClicked()
{
    if(loading)
        return;
    if(videoListStyle == VideoListStyle::AllStyle)
        return;
    curKind.clear();
    curTag.clear();
    //高亮首页，清除其他分类按钮高亮
    auto kindBtns = ui->classifys->findChildren<QPushButton *>();
    for(auto& kindBtn:kindBtns)
    {
        if(kindBtn == homeBtn)
            kindBtn->setStyleSheet(KIND_ACTIVE);
        else
            kindBtn->setStyleSheet(KIND_NORMAL);
    }
    //首页不显示标签
    auto tagBtns = ui->labels->findChildren<QPushButton*>();
    for(auto& tagBtn:tagBtns)
    {
        ui->labelHLayout->removeWidget(tagBtn);
        delete tagBtn;
    }
    ui->labels->hide();
    ui->selectSearchBox->setFixedHeight(40);

    clearLayoutVideos();
    setVideoListStyle(VideoListStyle::AllStyle);
    requestVideoList();
}

void HomePageWidget::onKindBtnClicked(QPushButton *clickedKindBtn)
{
    if(loading)
        return;

    const QString Kind = clickedKindBtn->text();
    if(Kind == curKind)
    {
        return;
    }
    curKind = Kind;
    curTag.clear();
    //设置当前选中分类按钮高亮
    clickedKindBtn->setStyleSheet(KIND_ACTIVE);
    //清除其他分类按钮高亮
    //获取classifys中类型为QPushButton *的孩子
    auto kindBtns = ui->classifys->findChildren<QPushButton *>();
    for(auto& kindBtn:kindBtns)
    {
        if(kindBtn!=clickedKindBtn)
        kindBtn->setStyleSheet(KIND_NORMAL);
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
    setVideoListStyle(VideoListStyle::KindStyle);
    requestVideoList();
}

void HomePageWidget::onTagBtnClicked(QPushButton *clickedTagBtn)
{
    if(loading)
        return;

    const QString Tag = clickedTagBtn->text();
    if(Tag == curTag )
        return;
    curTag = Tag;
    //设置当前选中标签按钮高亮
    clickedTagBtn->setStyleSheet(TAG_ACTIVE);
    //清除其他标签按钮高亮
    auto tagBtns = ui->labels->findChildren<QPushButton *>();
    for(auto& tagBtn:tagBtns)
    {
        if(tagBtn!=clickedTagBtn)
            tagBtn->setStyleSheet(TAG_NORMAL);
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
    setVideoListStyle(VideoListStyle::TagStyle);
    requestVideoList();
}

void HomePageWidget::onRefreshBtnClicked()
{
    if(loading)
        return;

    clearLayoutVideos();
    //重新发送获取视频请求
    requestVideoList();
}

void HomePageWidget::onTopBtnClicked()
{
    ui->videoScroll->verticalScrollBar()->setValue(0);
}

void HomePageWidget::updateVideoList()
{
    loading = false;
    // 获取视频列表
    auto dataCenter = model::DataCenter::getInstance();
    auto videoList = dataCenter->getVideoListPtr()->getVideoList();
    LOG() << "服务器获取的视频个数为：" << videoList.size();
    for(int i = ui->videoGLayout->count();i<videoList.size();i++)
    {
        VideoBox* videoBox = new VideoBox(videoList[i], nullptr, true);
        ui->videoGLayout->addWidget(videoBox,i/4,i%4);
    }
    LOG() << "添加到layout的视频个数为：" << ui->videoGLayout->count();
}

void HomePageWidget::onSearchVideos(const QString &searchText)
{
    if(loading)
        return;
    Q_UNUSED(searchText);

    //清空界面视频列表
    clearLayoutVideos();
    //搜索结果与分类、标签无关，取消它们的选中高亮
    curKind.clear();
    curTag.clear();
    for(auto& kindBtn : ui->classifys->findChildren<QPushButton*>())
        kindBtn->setStyleSheet(KIND_NORMAL);
    for(auto& tagBtn : ui->labels->findChildren<QPushButton*>())
        tagBtn->setStyleSheet(TAG_NORMAL);
    //从服务器获取搜索视频
    setVideoListStyle(VideoListStyle::SearchStyle);
    requestVideoList();
}

void HomePageWidget::onScrollBarValueChanged(int value)
{
    if(loading)
        return;

    auto dataCenter = model::DataCenter::getInstance();
    // 如果所有视频都已经获取完了，就不用再获取下一页了
    auto videoListPtr = dataCenter->getVideoListPtr();
    if(videoListPtr->getVideoTotalCount() > 0
            && videoListPtr->getVideoCount() >= videoListPtr->getVideoTotalCount())
        return;

    // 当垂直滚动条划到最下面时，自动获取下一页视频
    if(value == ui->videoScroll->verticalScrollBar()->maximum())
        requestVideoList();
}

