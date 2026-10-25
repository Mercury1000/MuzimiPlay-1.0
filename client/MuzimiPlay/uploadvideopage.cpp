#include "uploadvideopage.h"
#include "ui_uploadvideopage.h"
#include "muzimiplayer.h"
#include <QFileDialog>
#include <QPixmap>
#include <QTextCursor>
#include "util.h"
#include "model/datacenter.h"

UploadVideoPage::UploadVideoPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UploadVideoPage)
{
    ui->setupUi(this);

    //获取所有分类
    auto dataCenter = model::DataCenter::getInstance();
    auto KindAndTag = dataCenter->getKindAndTagPtr();
    ui->kinds->addItems(KindAndTag->getAllKinds());
    ui->kinds->setCurrentIndex(-1);

    //提交按钮
    connect(ui->commitBtn, &QPushButton::clicked, this,
            &UploadVideoPage::onCommitBtnClicked);
    //标题输入框字数提示
    connect(ui->videoTitle, &QLineEdit::textChanged, this,
            &UploadVideoPage::onLineEditTextChanged);
    //简介输入框字数提示
    connect(ui->plainTextEdit, &QPlainTextEdit::textChanged, this,
            &UploadVideoPage::onPlainEditTextChanged);
    //更换封面图按钮
    connect(ui->changeButton, &QPushButton::clicked, this,
            &UploadVideoPage::onChangeBtnClicked);
    //标签随分类改变
    connect(ui->kinds, &QComboBox::currentTextChanged, this,
            &UploadVideoPage::onUpdateTags);
}

UploadVideoPage::~UploadVideoPage()
{
    delete ui;
}

void UploadVideoPage::onCommitBtnClicked()
{
    //视频上传成功，切换到我的页面
    emit switchMySelfPage(MyPage);
}

void UploadVideoPage::onLineEditTextChanged(const QString &text)
{
    //获取已经输入的文本
    QString leftWord = ui->leftWord->text(); //获取最大输入文本
    int wordCount = text.size(); //获取输入框文本字数

    //从界面截取出能容纳的总字数: 9/80, 截取到的就是80
    int linePos = leftWord.indexOf('/');
    QString totalWords = leftWord.mid(linePos+1);

    //字数未超上限才更新已输入字数
    if(wordCount <= totalWords.toInt()){
        ui->leftWord->setText(QString::number(wordCount) + "/" + totalWords);
    }else
    {
        LOG() << "标题文本超过80个字";
        ui->videoTitle->setText(text.mid(0,80)); //截除多余文本
    }
}

void UploadVideoPage::onPlainEditTextChanged()
{
    //获取已经输入的文本
    QString text = ui->plainTextEdit->toPlainText();
    int wordCount = text.size();

    //从界面截取出能容纳的总字数: 27/1000, 截取到的就是1000
    QString leftWord = ui->briefLeftWord->text();
    int linePos = leftWord.indexOf('/');
    QString totalWords = leftWord.mid(linePos+1);

    if(totalWords.toInt() - wordCount >= 0){
        ui->briefLeftWord->setText(QString::number(wordCount) + "/" + totalWords);
    }else{
        //超出上限，截断多余文本
        ui->plainTextEdit->setPlainText(text.mid(0, totalWords.toInt()));

        //将光标移到文本末尾，使滚动条一直在末尾
        QTextCursor textCursor = ui->plainTextEdit->textCursor();//获取当前光标
        //QTextCursor::End 移动到文本末尾，QTextCursor::MoveAnchor 光标移动时不创建选区
        textCursor.movePosition(QTextCursor::End, QTextCursor::MoveAnchor);
        ui->plainTextEdit->setTextCursor(textCursor);
    }
}

void UploadVideoPage::onChangeBtnClicked()
{
    //选择本地图片作为封面，上传多个封面时使用最新的封面
    QString coverImagePath = QFileDialog::getOpenFileName(nullptr,"选择视频封面图","",
                                                          tr("Images (*.png *.xpm *.jpg)"));
    if(coverImagePath.isEmpty())
    {
        LOG() << "用户取消上传封面";
        return;
    }
    //将获取到的视频封面图显示到界面,进行尺寸拉伸
    QPixmap pixmap(coverImagePath);
    pixmap = pixmap.scaled(ui->imageLabel->size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    ui->imageLabel->setPixmap(pixmap);
    repaint();
}

void UploadVideoPage::onUpdateTags(const QString &kind)
{
    addTags(kind);
}

void UploadVideoPage::addTags(const QString &kind)
{
    //清除之前标签
    auto oldtags = ui->tagWidget->findChildren<QPushButton*>();
    for(auto& oldtag:oldtags)
    {
        ui->tagLayout->removeWidget(oldtag);
        delete oldtag;
    }
    //删除空白间距
    QLayoutItem* spaceItem = ui->tagLayout->itemAt(ui->tagLayout->count()-1);
    ui->tagLayout->removeItem(spaceItem);

    //获取kind对应标签
    if(kind.isEmpty())
        return;
    auto dataCenter = model::DataCenter::getInstance();
    auto KindAndTag = dataCenter->getKindAndTagPtr();
    auto tags = KindAndTag->getTagsByKind(kind);
    for(auto& tag:tags)
    {
        QPushButton* tagBtn = new QPushButton(ui->tagWidget);
        tagBtn->setText(tag);
        tagBtn->setFixedSize(98,49);
        tagBtn->setCheckable(true);
        tagBtn->setStyleSheet("QPushButton{"
                              "border : 1px solid #4A7549;"
                              "border-radius : 4px;"
                              "color : #4A7549;"
                              "font-family : 微软雅黑;"
                              "font-size : 16px;"
                              "background-color : #FFFFFF;}"
                              "QPushButton:hover{"
                              "background-color : #F7FBF1;}"
                              "QPushButton:checked{"
                              "border : 1px solid #4A7549;"
                              "background-color : #4A7549;"
                              "color : #FFFFFF;}"
                              "QPushButton:checked:hover{"
                              "background-color : #3B6939;}"
                              "QPushButton:unchecked{"
                              "background-color : #FFFFFF;"
                              "color : #4A7549;}");
        ui->tagLayout->addWidget(tagBtn);
    }
    ui->tagLayout->insertSpacing(tags.size(),ui->tagWidget->width()-(98+20)*tags.size());
    ui->tagLayout->setSpacing(20);
}
