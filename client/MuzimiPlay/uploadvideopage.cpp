#include "uploadvideopage.h"
#include "ui_uploadvideopage.h"
#include "muzimiplayer.h"
#include <QFileDialog>
#include <QPixmap>
#include <QTextCursor>
#include "util.h"
#include "toast.h"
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
    ui->downIcon->hide();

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
    //上传视频成功
    connect(dataCenter,&model::DataCenter::uploadVideoDone,this,
            &UploadVideoPage::uploadVideoDone);
    //上传视频封面图成功
    connect(dataCenter,&model::DataCenter::uploadPhotoDone,this,[=](const QString& fileId,QWidget* who){
        if(who ==ui->imageLabel){
            coverImageId = fileId;
            isUploadPhotoDone = true;}});
    //上传视频信息成功
    connect(dataCenter,&model::DataCenter::uploadVideoDescDone,this,
            [=]{resetPage();emit switchMySelfPage(MyselfPage);});

}

UploadVideoPage::~UploadVideoPage()
{
    delete ui;
}

void UploadVideoPage::setVideoTitle(const QString videoPath)
{
    this->videoPath = videoPath;
    int pos = videoPath.lastIndexOf('/')+1;
    QString videoTitle = videoPath.mid(pos);
    ui->videoTitle->setText(videoTitle);
    ui->fileName->setText(videoTitle);
}

void UploadVideoPage::onCommitBtnClicked()
{
    if(!isUploadVideoDone){
        Toast::showMessage("请等待视频上传成功");
        return;
    }
    if(!isUploadPhotoDone){
        Toast::showMessage("请等待视频封面上传成功");
        return;
    }
    if(!isGetDurationDone)
    {
        Toast::showMessage("请等待视频时长获取成功");
        return;
    }

    model::VideoDesc videoDesc;
    videoDesc.videoFileId = videoFileId;
    videoDesc.photoFileId = coverImageId;
    videoDesc.videoTitle = ui->videoTitle->text();
    videoDesc.videoDesc = ui->plainTextEdit->toPlainText();
    videoDesc.kind = ui->kinds->currentText();
    videoDesc.duration = duration;
    QList<QPushButton*> tagBtns = ui->tagContent->findChildren<QPushButton*>();
    for(auto& tagBtn:tagBtns)
    {
        if(tagBtn->isChecked())
            videoDesc.tags.append(tagBtn->text());
    }
    if(videoDesc.tags.size()>5)
    {
        Toast::showMessage("最多只能选择5个标签");
        return;
    }
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->uploadVideoDescAsync(videoDesc);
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

    //上传到服务器
    uploadPhoto(coverImagePath);
}

void UploadVideoPage::onUpdateTags(const QString &kind)
{
    addTags(kind);
}

void UploadVideoPage::uploadVideoDone(const QString &videoFileId)
{
    ui->uploadProgress->setText("上传完成");
    ui->downIcon->show();
    this->videoFileId = videoFileId;
    isUploadVideoDone = true;

    //设置视频首帧
    QString firstframe = MpvPlayer::getVideoFirstFrame(videoPath);
    if(firstframe.isEmpty())
    {
        LOG()<<"获取视频首帧失败";
        return;
    }
    QPixmap pixmap(firstframe);
    pixmap = pixmap.scaled(ui->imageLabel->size(),Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
    ui->imageLabel->setPixmap(pixmap);

    //封面上传到服务器
    uploadPhoto(firstframe);
    QFile::remove(firstframe);

    //获取视频总时长
    mpvPlayer = new MpvPlayer();
    mpvPlayer->loadVideo(videoPath);
    connect(mpvPlayer,&MpvPlayer::durationChanged,this,&UploadVideoPage::getDurationDone);
    connect(mpvPlayer,&MpvPlayer::loadFailed,this,&UploadVideoPage::loadVideoFailed);
}

void UploadVideoPage::getDurationDone(double duration)
{
    LOG() << duration;
    this->duration = duration;
    isGetDurationDone =true;
    mpvPlayer->deleteLater();
    mpvPlayer = nullptr;
}

void UploadVideoPage::loadVideoFailed()
{
    LOG() << "视频文件打不开:" << videoPath;
    Toast::showMessage("视频文件无法打开");
    mpvPlayer->deleteLater();
    mpvPlayer = nullptr;
}

void UploadVideoPage::uploadPhoto(const QString &photoPath)
{
    QByteArray imageData = loadFileToByteArray(photoPath);
    if(imageData.isEmpty()){
        LOG() <<"读取封面图失败！！！";
        return;
    }
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->uploadPhotoAsync(imageData,ui->imageLabel);
}

void UploadVideoPage::resetPage()
{
    ui->fileName->setText("【这里是文件名】直接取源文件名称即可");
    ui->imageLabel->setStyleSheet("#imageLabel{"
                                  "border-image :"
                                  "url(:/images/uploadVideoPage/fengmian.png);}");
    ui->uploadProgress->setText("上传中...");
    ui->plainTextEdit->clear();
    ui->videoTitle->clear();
    ui->downIcon->hide();

    isUploadPhotoDone = false;
    isUploadVideoDone = false;
    isGetDurationDone = false;
    videoFileId = "";
    coverImageId = "";
    duration = 0;

    addTags("");
    // commbox默认不选中
    ui->kinds->setCurrentIndex(-1);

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


