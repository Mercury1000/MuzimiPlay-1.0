#include "myselfwidget.h"
#include "ui_myselfwidget.h"
#include "videobox.h"
#include "util.h"
#include <QFileDialog>
#include <QFileInfo>
#include "muzimiplayer.h"
#include "modifymyselfdialog.h"
#include "model/datacenter.h"

MyselfWidget::MyselfWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MyselfWidget)
{
    ui->setupUi(this);
    initUI();
}

MyselfWidget::~MyselfWidget()
{
    delete ui;
}

void MyselfWidget::initUI()
{
    ui->attentionBtn->hide();
    ui->avatarBtn->changeMode(true);
    connect(ui->avatarBtn, &AvatarButton::clicked, this,&MyselfWidget::onAvatarBtnClicked);
    connect(ui->settingBtn, &AvatarButton::clicked, this,&MyselfWidget::onSettingBtnClicked);
    connect(ui->uploadVideoBtn, &QPushButton::clicked, this,&MyselfWidget::onUploadVideoBtnClicked);

#ifdef TEST_UI
    //往视频显示区域添加VideoBox--测试
    int resourceId = 10000;
    for(int i=0;i<20;i++)
    {
        model::VideoInfo videoInfo;
        resourceId++;
        videoInfo.photoFileId = QString::number(resourceId++);
        videoInfo.videoFileId = QString::number(resourceId++);
        videoInfo.likeCount =1234;
        videoInfo.playCount =114514;
        videoInfo.videoDesc ="【菲比啾比】菲比：这才是摇滚";
        videoInfo.videoTitle ="【菲比啾比】菲比：这才是摇滚";
        videoInfo.nickName = "用户昵称";
        videoInfo.videoDuration =10000;
        videoInfo.videoUpTime ="2026-09-20 17:00:50";
        VideoBox* box = new VideoBox(videoInfo,this);
        ui->layout->addWidget(box,i/4,i%4);
    }
#endif
}

void MyselfWidget::onAvatarBtnClicked()
{
    //获取文件路径
    QString filepath = QFileDialog::getOpenFileName(nullptr,"请上传头像图片","",tr("Images (*.jpg *.png *.jpeg)"));
    if(filepath.isEmpty())
        return;
    LOG() << filepath;

    //读取文件
    QByteArray data=loadFileToByteArray(filepath);
    if(data.isEmpty())
    {
        LOG() << "文件读取失败";
        return;
    }
    //解析图片并设置头像
    ui->avatarBtn->setIcon(makeRoundIcon(data,ui->avatarBtn->width()/2));

    //上传图片数据到服务器
}

void MyselfWidget::onSettingBtnClicked()
{
    ModifyMyselfDialog *dialog =new ModifyMyselfDialog();
    dialog->exec();
    dialog->deleteLater();
}

void MyselfWidget::onUploadVideoBtnClicked()
{
    //1. 弹出打开文件对话框，让用户选择要上传的视频文件
    QString videoFilePath = QFileDialog::getOpenFileName(nullptr,"上传视频","",
                                                         tr("Videos (*.mp4 *.rmvb *.avi *.mov)"));
    if(videoFilePath.isEmpty())
    {
        LOG() <<"取消上传文件";
        return;
    }
    LOG() << videoFilePath;
    //2. 视频大小限制，上限为4G
    QFileInfo fileInfo(videoFilePath);
    int64_t fileSize = fileInfo.size();
    if(fileSize > 4LL*1024*1024*1024){
        LOG()<<"视频文件必须小于4G";
        return;
    }

    //3. 通知主窗口切换到上传视频页面
    emit switchUploadVideoPage(UploadPage);
}
