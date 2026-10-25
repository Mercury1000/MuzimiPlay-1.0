#include "homepagewidget.h"
#include "ui_homepagewidget.h"
#include <QVBoxLayout>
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
    for(int i=0;i<16;i++)
    {
        VideoBox* videoBox = new VideoBox();
        ui->videoGLayout->addWidget(videoBox,i/4,i%4);
    }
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

void HomePageWidget::onKindBtnClicked(QPushButton *clickedKindBtn)
{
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
    auto TagAndKindPtr = model::DataCenter::getInstance()->getKindAndTagPtr();
    resetTags(TagAndKindPtr->getTagsByKind(clickedKindBtn->text()));
}

void HomePageWidget::onTagBtnClicked(QPushButton *clickedTagBtn)
{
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
}

void HomePageWidget::onRefreshBtnClicked()
{
    LOG() << "刷新按钮点击";
}

void HomePageWidget::onTopBtnClicked()
{
    LOG() << "置顶按钮点击";
}

