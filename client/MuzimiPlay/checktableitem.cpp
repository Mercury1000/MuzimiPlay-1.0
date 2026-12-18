#include "checktableitem.h"
#include "ui_checktableitem.h"
#include "model/datacenter.h"
#include "confirmdialog.h"
#include "util.h"
#include "toast.h"
CheckTableItem::CheckTableItem(const model::VideoInfo &videoInfo, QWidget *parent)
    : videoInfo(videoInfo)
    , QWidget(parent)
    , ui(new Ui::CheckTableItem)
{
    ui->setupUi(this);
    ui->videoUserId->setText(videoInfo.userId);
    ui->videoTitleLabel->setText(videoInfo.videoTitle);
    ui->nickNameLabel->setText(videoInfo.nickName);
    updateVideoStatusUI();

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
    connect(dataCenter,&model::DataCenter::checkVideoDone,this,[=](){
        if(Operation::Check == pendingOperation)
            pendingOperation = Operation::None;
    });
    connect(dataCenter,&model::DataCenter::putupVideoDone,this,[=](){
        if(Operation::PutUp == pendingOperation)
            pendingOperation = Operation::None;
    });
    connect(dataCenter,&model::DataCenter::putdownVideoDone,this,[=](){
        if(Operation::PutDown == pendingOperation)
            pendingOperation = Operation::None;
    });
    connect(dataCenter,&model::DataCenter::checkVideoFailed,this,[=](){
        if(Operation::Check != pendingOperation)
            return;
        rollbackOperation();
        Toast::showMessage("视频审核失败");
    });
    connect(dataCenter,&model::DataCenter::putupVideoFailed,this,[=](){
        if(Operation::PutUp != pendingOperation)
            return;
        rollbackOperation();
        Toast::showMessage("视频上架失败");
    });
    connect(dataCenter,&model::DataCenter::putdownVideoFailed,this,[=](){
        if(Operation::PutDown != pendingOperation)
            return;
        rollbackOperation();
        Toast::showMessage("视频下架失败");
    });
    connect(dataCenter,&model::DataCenter::downloadPhotoDone,this,[=](const QString& photoFileId,QByteArray imageData)
    {
        if(photoFileId!= videoInfo.photoFileId)
            return;
        QPixmap pixmap;pixmap.loadFromData(imageData);
        if(pixmap.isNull())
            return;
        //按钮不设 iconSize 时图标只画 16×16，封面要等比铺满按钮再居中裁切
        QSize btnSize = ui->videoBtn->size();
        QPixmap scaled = pixmap.scaled(btnSize,Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
        QPixmap cover = scaled.copy((scaled.width()-btnSize.width())/2,
                                    (scaled.height()-btnSize.height())/2,
                                    btnSize.width(),btnSize.height());
        ui->videoBtn->setIconSize(btnSize);
        ui->videoBtn->setIcon(QIcon(cover));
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

void CheckTableItem::updateVideoStatusUI()
{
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
}

void CheckTableItem::rollbackOperation()
{
    videoInfo = previousVideoInfo;
    pendingOperation = Operation::None;
    updateVideoStatusUI();
    ui->statusBtn->setStyleSheet(styleSheet[ui->statusBtn->text()]);
    ui->operationBtn->setStyleSheet(styleSheet[ui->operationBtn->text()]);
    ui->operationBtn2->setStyleSheet(styleSheet[ui->operationBtn2->text()]);

    auto checkVideoList = model::DataCenter::getInstance()->getCheckVideoListPtr();
    checkVideoList->updateVideoCheckInfo(videoInfo.videoId,
                                         static_cast<model::VideoStatus>(videoInfo.videoStatus),
                                         videoInfo.checkerName, videoInfo.checkerId,
                                         videoInfo.checkerAvatar);
}

void CheckTableItem::initStyleSheet()
{
    styleSheet.insert("待审核", "#statusBtn{border:none;"
                                "background-color:#FBF3E0;"
                                "font-size:12px;"
                                "color:#C08A2D;"
                                "padding:2px 10px;"
                                "border-radius:17px;}");

    styleSheet.insert("通过", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "padding:0px;"
                              "background-color:#BCF0B4;"
                              "border-radius:9px;"
                              "color:#3B6939;}"
                              "#operationBtn:hover{background-color:#B0E3A9;}"
                              "#operationBtn:pressed{background-color:#ACCAA9;}");

    styleSheet.insert("驳回", "#operationBtn2{border:none;"
                              "font-size:14px;"
                              "padding:0px;"
                              "background-color:#FDECEA;"
                              "border-radius:9px;"
                              "color:#D9534F;}"
                              "#operationBtn2:hover{border:1px solid #D9534F;}"
                              "#operationBtn2:pressed{background-color:#D9534F;color:#FFFFFF;}");

    styleSheet.insert("已审核", "#statusBtn{border:none;"
                                "background-color:#BCF0B4;"
                                "font-size:12px;"
                                "color:#3B6939;"
                                "padding:2px 10px;"
                                "border-radius:17px;}");

    styleSheet.insert("下架", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "padding:0px;"
                              "background-color:transparent;"
                              "border-radius:9px;"
                              "color:#424940;}"
                              "#operationBtn:hover{background-color:#E5EADF;}"
                              "#operationBtn:pressed{background-color:#D3D8CE;}");

    styleSheet.insert("已下架", "#statusBtn{border:none;"
                                "background-color:#F1F5EC;"
                                "font-size:12px;"
                                "color:#666666;"
                                "padding:2px 10px;"
                                "border-radius:17px;}");

    styleSheet.insert("上架", "#operationBtn{border:none;"
                              "font-size:14px;"
                              "padding:0px;"
                              "background-color:#BCF0B4;"
                              "border-radius:9px;"
                              "color:#3B6939;}"
                              "#operationBtn:hover{background-color:#B0E3A9;}"
                              "#operationBtn:pressed{background-color:#ACCAA9;}");

    styleSheet.insert("已驳回", "#statusBtn{border:none;"
                                "background-color:#FDECEA;"
                                "font-size:12px;"
                                "color:#D9534F;"
                                "padding:2px 10px;"
                                "border-radius:17px;}");

    styleSheet.insert("--", "#operationBtn{border:none;"
                            "font-size:14px;"
                            "padding:0px;"
                            "background-color:transparent;"
                            "color:#999999;}");
}

void CheckTableItem::onVideoBtnClicked()
{
    playerPage = new PlayerPage(videoInfo);
    playerPage->setPlayPage("systemPage");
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
    if(Operation::None != pendingOperation)
        return;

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
            previousVideoInfo = videoInfo;
            pendingOperation = Operation::Check;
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
            previousVideoInfo = videoInfo;
            pendingOperation = Operation::PutUp;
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
            previousVideoInfo = videoInfo;
            pendingOperation = Operation::PutDown;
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
    if(Operation::None != pendingOperation)
        return;

    auto dataCenter = model::DataCenter::getInstance();
    ConfirmDialog* confirmDlg = new ConfirmDialog();
    confirmDlg->setText("确认驳回视频吗?");
    confirmDlg->exec();
    if(confirmDlg->IsConfirm()){
        previousVideoInfo = videoInfo;
        pendingOperation = Operation::Check;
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
