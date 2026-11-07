#include "checktableitem.h"
#include "ui_checktableitem.h"
#include "model/datacenter.h"
#include "confirmdialog.h"
#include "util.h"
CheckTableItem::CheckTableItem(const model::VideoInfo &videoInfo, QWidget *parent)
    : videoInfo(videoInfo)
    , QWidget(parent)
    , ui(new Ui::CheckTableItem)
{
    ui->setupUi(this);
    ui->videoUserId->setText(videoInfo.userId);
    ui->videoTitleLabel->setText(videoInfo.videoTitle);
    ui->nickNameLabel->setText(videoInfo.nickName);
    if(model::VideoStatus::waitForChecking == videoInfo.videoStatus){
        ui->checkerLabel->setText("--");
    }else{
        ui->checkerLabel->setText(videoInfo.checkerName);
    }

    //状态和操作按钮
    ui->operationBtn->move(1186,51);
    ui->operationBtn2->hide();
    switch (videoInfo.videoStatus) {
    case model::VideoStatus::waitForChecking:
        ui->statusBtn->setText("待审核");
        ui->operationBtn->setText("通过");
        ui->operationBtn->move(1156,51);
        ui->operationBtn2->setText("驳回");
        ui->operationBtn2->show();
        break;
    case model::VideoStatus::reject:
        ui->statusBtn->setText("已驳回");
        ui->operationBtn->setText("--");
        break;
    case model::VideoStatus::putaway:
        ui->statusBtn->setText("已审核");
        ui->operationBtn->setText("下架");
        break;
    case model::VideoStatus::discard:
        ui->statusBtn->setText("已下架");
        ui->operationBtn->setText("上架");
        break;
    default:
        break;
    }

    initStyleSheet();
    ui->statusBtn->setStyleSheet(styleSheet[ui->statusBtn->text()]);
    ui->operationBtn->setStyleSheet(styleSheet[ui->operationBtn->text()]);
    ui->operationBtn2->setStyleSheet(styleSheet[ui->operationBtn2->text()]);

    connect(ui->videoBtn,&QPushButton::clicked,this,&CheckTableItem::onVideoBtnClicked);
    //操作按钮点击
    connect(ui->operationBtn,&QPushButton::clicked,this,&CheckTableItem::onOperatorBtnClicked);
    //点击驳回按钮
    connect(ui->operationBtn2,&QPushButton::clicked,this,&CheckTableItem::onOperatorBtn2Clicked);
    //视频封面
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,[=](const QString& photoFileId,QByteArray imageData)
    {
        if(photoFileId!= videoInfo.photoFileId)
            return;
        QPixmap pixmap;pixmap.loadFromData(imageData);
        ui->videoBtn->setIcon(QIcon(pixmap));
    });
    //播放页头像设置
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,[=](const QString& photoFileId,QByteArray imageData){
        if(photoFileId != videoInfo.userAvatarId)
            return;
        if(playerPage)
            playerPage->setUserAvatar(imageData);
    });
    dataCenter->downloadPhotoAsync(videoInfo.photoFileId);
}

CheckTableItem::~CheckTableItem()
{
    delete ui;
}

void CheckTableItem::initStyleSheet()
{
    styleSheet.insert("待审核", "#statusBtn{border:none;"
                                "background-color:#FBF3E0;"
                                "font-size:12px;"
                                "color:#C08A2D;"
                                "border-radius:10px;}");

    styleSheet.insert("通过", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "color:#4A7549;}");

    styleSheet.insert("驳回", "#operationBtn2{border:none;"
                              "font-size:14px;"
                              "color:#D9534F;}");

    styleSheet.insert("已审核", "#statusBtn{border:none;"
                                "background-color:#CFE3C9;"
                                "font-size:12px;"
                                "color:#3b4b38;"
                                "border-radius:10px;}");

    styleSheet.insert("下架", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "color:#D9534F;}");

    styleSheet.insert("已下架", "#statusBtn{border:none;"
                                "background-color:#F0F0F0;"
                                "font-size:12px;"
                                "color:#999999;"
                                "border-radius:10px;}");

    styleSheet.insert("上架", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "color:#4A7549;}");

    styleSheet.insert("已驳回", "#statusBtn{border:none;"
                                "background-color:#FDECEA;"
                                "font-size:12px;"
                                "color:#D9534F;"
                                "border-radius:10px;}");

    styleSheet.insert("--", "#operationBtn{border:none;"
                            "font-size:14px;"
                            "color:#999999;}");
}

void CheckTableItem::onVideoBtnClicked()
{
    playerPage = new PlayerPage(videoInfo);
    auto dataCenter = model::DataCenter::getInstance();
    if(videoInfo.userAvatarId.isEmpty()){
        QByteArray imageData = loadFileToByteArray(":/images/homePage/profile.png");
        playerPage->setUserAvatar(imageData);
    }else{
        dataCenter->downloadPhotoAsync(videoInfo.userAvatarId);
    }
    //审核页不拉取弹幕，但要清空上个视频的弹幕缓存
    dataCenter->getBarrageData().clear();
    playerPage->show();
    playerPage->startPlaying();
}

void CheckTableItem::onOperatorBtnClicked()
{
    //操作按钮文本：待审核-"通过"，已审核-"下架"，已下架-"上架"
    QString btnText = ui->operationBtn->text();
    auto dataCenter = model::DataCenter::getInstance();
    ConfirmDialog* confirmDlg = new ConfirmDialog();
    model::VideoStatus videoStatus = static_cast<model::VideoStatus>(videoInfo.videoStatus);
    bool changed = false;
    if("通过" == btnText){
        confirmDlg->setText("确定审核通过吗?");
        confirmDlg->exec();
        if(confirmDlg->IsConfirm()){
            ui->statusBtn->setText("已审核");
            ui->operationBtn->setText("下架");
            ui->operationBtn->move(1186, 51);
            ui->operationBtn2->hide();
            videoStatus = model::putaway;
            dataCenter->checkVideoAsync(videoInfo.videoId, true);
            changed = true;
        }
    }else if("上架" == btnText){
        confirmDlg->setText("确定上架视频吗?");
        confirmDlg->exec();
        if(confirmDlg->IsConfirm()){
            ui->statusBtn->setText("已审核");
            ui->operationBtn->setText("下架");
            ui->operationBtn->move(1186, 51);
            ui->operationBtn2->hide();
            videoStatus = model::putaway;
            dataCenter->putupVideoAsync(videoInfo.videoId);
            changed = true;
        }
    }else if("下架" == btnText){
        confirmDlg->setText("确定下架视频吗?");
        confirmDlg->exec();
        if(confirmDlg->IsConfirm()){
            ui->statusBtn->setText("已下架");
            ui->operationBtn->setText("上架");
            ui->operationBtn->move(1186, 51);
            ui->operationBtn2->hide();
            videoStatus = model::discard;
            dataCenter->putdownVideoAsync(videoInfo.videoId);
            changed = true;
        }
    }else if("--" == btnText){
        LOG() << "视频已经下架，无需进行任何操作";
    }else{
        LOG() << "未知操作";
    }

    if(changed)
    {
        //修改按钮样式
        ui->statusBtn->setStyleSheet(styleSheet[ui->statusBtn->text()]);
        ui->operationBtn->setStyleSheet(styleSheet[ui->operationBtn->text()]);
        ui->operationBtn2->setStyleSheet(styleSheet[ui->operationBtn2->text()]);

        //修改CheckTableItem对应的视频信息
        auto myselfInfo = dataCenter->getMyselfInfo();
        ui->checkerLabel->setText(myselfInfo->nickname);
        videoInfo.videoStatus = videoStatus;
        videoInfo.checkerId = myselfInfo->userId;
        videoInfo.checkerName = myselfInfo->nickname;
        videoInfo.checkerAvatar = myselfInfo->avatarFileId;

        //修改DataCenter中的视频审核信息
        auto checkVideoList = dataCenter->getCheckVideoListPtr();
        checkVideoList->updateVideoCheckInfo(videoInfo.videoId, videoStatus,
                                             myselfInfo->nickname, myselfInfo->userId,
                                             myselfInfo->avatarFileId);
    }

    delete confirmDlg;
}

void CheckTableItem::onOperatorBtn2Clicked()
{
    auto dataCenter = model::DataCenter::getInstance();
    ConfirmDialog* confirmDlg = new ConfirmDialog();
    confirmDlg->setText("确认驳回视频吗?");
    confirmDlg->exec();
    if(confirmDlg->IsConfirm()){
        ui->statusBtn->setText("已驳回");
        ui->operationBtn->setText("--");
        ui->operationBtn->move(1186, 51);
        ui->operationBtn2->hide();
        ui->statusBtn->setStyleSheet(styleSheet[ui->statusBtn->text()]);
        ui->operationBtn->setStyleSheet(styleSheet[ui->operationBtn->text()]);
        ui->operationBtn2->setStyleSheet(styleSheet[ui->operationBtn2->text()]);

        auto myselfInfo = dataCenter->getMyselfInfo();
        ui->checkerLabel->setText(myselfInfo->nickname);

        //修改CheckTableItem对应的视频信息
        videoInfo.videoStatus = model::VideoStatus::reject;
        videoInfo.checkerId = myselfInfo->userId;
        videoInfo.checkerName = myselfInfo->nickname;
        videoInfo.checkerAvatar = myselfInfo->avatarFileId;

        //修改DataCenter中的视频审核信息
        auto checkVideoList = dataCenter->getCheckVideoListPtr();
        checkVideoList->updateVideoCheckInfo(videoInfo.videoId, model::VideoStatus::reject,
                                             myselfInfo->nickname, myselfInfo->userId,
                                             myselfInfo->avatarFileId);

        dataCenter->checkVideoAsync(videoInfo.videoId, false);
    }
    delete confirmDlg;
}
