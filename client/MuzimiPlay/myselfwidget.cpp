#include "myselfwidget.h"
#include "ui_myselfwidget.h"
#include "videobox.h"
#include "util.h"
#include <QFileDialog>
#include <QFileInfo>
#include <QScrollBar>
#include "muzimiplayer.h"
#include "toast.h"
#include "modifymyselfdialog.h"
#include "model/datacenter.h"
#include "confirmdialog.h"

MyselfWidget::MyselfWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MyselfWidget)
{
    ui->setupUi(this);
    initUI();
    connectSignalAndSlot();
}

MyselfWidget::~MyselfWidget()
{
    delete ui;
    delete login;
}

void MyselfWidget::getMyselfInfo()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfoPtr = dataCenter->getMyselfInfo();
    if(nullptr == myselfInfoPtr)
        dataCenter->getMyselfInfoAsync(); //首次获取数据并自动更新界面
    else
        getMyselfInfoDone(); //之前已经获取数据，需要更新界面
}

void MyselfWidget::getOtherUserInfo(const QString &userId)
{
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->getOtherUserInfoAsync(userId);
}

void MyselfWidget::loadMyselfInfo()
{
    currentViewUserId = "";
    isUserVideoListLoading = false;
    pendingAttentionUserId.clear();
    //加载个人信息
    getMyselfInfo();
    //加载个人视频
    getUserVideoList(currentViewUserId,1);
}

void MyselfWidget::loadOtherUserInfo(const QString &OtherUserId)
{
    currentViewUserId = OtherUserId;
    isUserVideoListLoading = false;
    pendingAttentionUserId.clear();
    //加载其他用户信息
    getOtherUserInfo(OtherUserId);
    //加载其他用户视频
    getUserVideoList(OtherUserId,1);
}

void MyselfWidget::initUI()
{
    login = new Login();
    ui->layout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
#ifndef TEST_UI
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

void MyselfWidget::connectSignalAndSlot()
{
    connect(ui->avatarBtn, &AvatarButton::clicked, this,&MyselfWidget::onAvatarBtnClicked);
    connect(ui->settingBtn, &AvatarButton::clicked, this,&MyselfWidget::onSettingBtnClicked);
    connect(ui->uploadVideoBtn, &QPushButton::clicked, this,&MyselfWidget::onUploadVideoBtnClicked);
    connect(ui->attentionBtn, &QPushButton::clicked, this,&MyselfWidget::onAttentionBtnClicked);
    connect(ui->nicknameBtn, &QPushButton::clicked, this,&MyselfWidget::onNickNameBtnClicked);
    connect(ui->quitBtn, &QPushButton::clicked, this,&MyselfWidget::onQuitBtnClicked);
    connect(ui->scrollArea->verticalScrollBar(), &QScrollBar::valueChanged, this,&MyselfWidget::onScrollBarValueChanged);
    auto dataCenter = model::DataCenter::getInstance();
    connect(dataCenter, &model::DataCenter::getMyselfInfoDone, this,&MyselfWidget::getMyselfInfoDone);
    //获取用户头像成功
    connect(dataCenter, &model::DataCenter::downloadPhotoDone, this,&MyselfWidget::getAvatarDone);
    //上传用户图片成功
    connect(dataCenter, &model::DataCenter::uploadPhotoDone, this,&MyselfWidget::uploadAvatarDone1);
    //修改用户头像id成功
    connect(dataCenter, &model::DataCenter::setAvatarDone, this,&MyselfWidget::uploadAvatarDone2);
    //获取用户视频列表成功
    connect(dataCenter, &model::DataCenter::getUserVideoListDone, this,&MyselfWidget::getUserVideoListDone);
    connect(dataCenter, &model::DataCenter::getUserVideoListFailed, this,&MyselfWidget::getUserVideoListFailed);
    //服务器删除视频成功
    connect(dataCenter, &model::DataCenter::removeVideoDone, this,&MyselfWidget::deleteVideoDone);
    //获取其他用户信息成功
    connect(dataCenter, &model::DataCenter::getOtherUserInfoDone, this,&MyselfWidget::getOtherUserInfoDone);
    //关注/取关用户成功
    connect(dataCenter, &model::DataCenter::newAttentionDone, this,&MyselfWidget::newAttentionDone);
    connect(dataCenter, &model::DataCenter::delAttentionDone, this,&MyselfWidget::delAttentionDone);
    connect(dataCenter, &model::DataCenter::newAttentionFailed, this,&MyselfWidget::newAttentionFailed);
    connect(dataCenter, &model::DataCenter::delAttentionFailed, this,&MyselfWidget::delAttentionFailed);
    //短信登录成功
    connect(login,&Login::loginSuccess,this,[=]{
        //清空临时用户信息
        dataCenter->clearUserInfo();
        loadMyselfInfo();
    });
    //退出登录成功
    connect(dataCenter, &model::DataCenter::logoutDone, this,&MyselfWidget::logoutDone);
    //修改用户昵称成功
    connect(dataCenter, &model::DataCenter::setNicknameDone, this,&MyselfWidget::setNicknameDone);
    //设置密码成功
    connect(dataCenter, &model::DataCenter::setPasswordDone, this, [=]{
        dataCenter->markPasswordSet();
    });
}

void MyselfWidget::hideWidget(bool isHide)
{
    // 临时用户需要隐藏界面上控件，非临时用户显示控件
    if (isHide) {
        ui->attentionBtn->hide();
        ui->attentionCountLabel->hide();
        ui->attentionLabel->hide();
        ui->fansLabel->hide();
        ui->fansCountLabel->hide();
        ui->likeLabel->hide();
        ui->likeCountLabel->hide();
        ui->playLabel->hide();
        ui->playCountLabel->hide();
        ui->settingBtn->hide();
        ui->quitBtn->hide();
        ui->uploadVideoBtn->hide();

        // scrollArea 隐藏后，控件的位置仍旧保留
        QSizePolicy sizePolicy = ui->scrollArea->sizePolicy();
        sizePolicy.setRetainSizeWhenHidden(true);
        ui->scrollArea->setSizePolicy(sizePolicy);
        ui->scrollArea->hide();

        sizePolicy = ui->titleBar->sizePolicy();
        sizePolicy.setRetainSizeWhenHidden(true);
        ui->titleBar->setSizePolicy(sizePolicy);
        ui->titleBar->hide();
    } else {
        ui->attentionBtn->show();
        ui->attentionCountLabel->show();
        ui->attentionLabel->show();
        ui->fansLabel->show();
        ui->fansCountLabel->show();
        ui->likeLabel->show();
        ui->likeCountLabel->show();
        ui->playLabel->show();
        ui->playCountLabel->show();
        ui->settingBtn->show();
        ui->quitBtn->show();
        ui->uploadVideoBtn->show();
        ui->scrollArea->show();
        ui->titleBar->show();
    }
}

void MyselfWidget::getUserVideoList(const QString &userId, int pageIndex)
{
    //如果获取的是第一页，需要清空界面视频信息以及DataCenter中保存的视频信息
    auto dataCenter = model::DataCenter::getInstance();
    auto userVideoList = dataCenter->getUserVideoListPtr();
    if(1 == pageIndex)
    {
        userVideoList->clearVideoList();
        clearVideoList();
    }
    //未登录时没有"我的视频"：服务端会话未登录会直接报错，这里直接不发请求
    if(userId.isEmpty() && !dataCenter->isLoggedIn())
    {
        isUserVideoListLoading = false;
        return;
    }
    isUserVideoListLoading = true;
    dataCenter->getUserVideoListAsync(userId,pageIndex,model::noStatus,"myPage");
}

void MyselfWidget::getUserVideoListDone(const QString &userId,const QString &whichPage)
{
    if("myPage" != whichPage || userId != currentViewUserId)
        return;

    isUserVideoListLoading = false;
    auto dataCenter = model::DataCenter::getInstance();
    auto userVideoList = dataCenter->getUserVideoListPtr();

    const int row = 4;
    for(int i = ui->layout->count();i < userVideoList->getVideoCount(); i++)
    {
        VideoBox* videoBox = new VideoBox(userVideoList->videoInfos[i]);
        if(userId.isEmpty()){
            videoBox->showMoreBtn();
            connect(videoBox,&VideoBox::delVideo,this,&MyselfWidget::deleteVideo);
        }
        ui->layout->addWidget(videoBox,i/row,i%row);
    }
}

void MyselfWidget::getUserVideoListFailed(const QString &whichPage)
{
    if("myPage" != whichPage)
        return;

    //静默失败：只复位加载状态，不弹提示。
    //未登录、会话过期等场景下的失败属于预期，弹窗只会打扰用户
    isUserVideoListLoading = false;
    LOG() << "获取用户视频列表失败";
}

void MyselfWidget::onScrollBarValueChanged(int value)
{
    if(0 == value || isUserVideoListLoading)
        return;

    if(value == ui->scrollArea->verticalScrollBar()->maximum())
    {
        auto dataCenter = model::DataCenter::getInstance();
        //未登录时不再翻页请求
        if(currentViewUserId.isEmpty() && !dataCenter->isLoggedIn())
            return;

        auto userVideoList = dataCenter->getUserVideoListPtr();
        int64_t totalCount = userVideoList->getVideoTotalCount();
        if(totalCount > 0 && userVideoList->getVideoCount() >= totalCount)
            return;

        //netclient 收到响应后已把 pageIndex 推进到下一页，这里直接取用
        isUserVideoListLoading = true;
        dataCenter->getUserVideoListAsync(currentViewUserId,userVideoList->getPageIndex(),model::noStatus,"myPage");
    }
}

void MyselfWidget::deleteVideoDone(const QString &videoId)
{
    getUserVideoList("",1);
}

void MyselfWidget::newAttentionDone()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto otherUserInfo = dataCenter->getOtherUserInfo();
    if(otherUserInfo == nullptr || otherUserInfo->userId != pendingAttentionUserId)
        return;

    //更新dataCenter
    otherUserInfo->followerCount++;
    otherUserInfo->isFollowing = true;
    //更新界面UI
    if(currentViewUserId == pendingAttentionUserId)
    {
        ui->fansCountLabel->setText(intToString(otherUserInfo->followerCount));
        ui->attentionBtn->changeStatus(true);
    }
    pendingAttentionUserId.clear();
}

void MyselfWidget::delAttentionDone()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto otherUserInfo = dataCenter->getOtherUserInfo();
    if(otherUserInfo == nullptr || otherUserInfo->userId != pendingAttentionUserId)
        return;

    otherUserInfo->followerCount--;
    otherUserInfo->isFollowing = false;
    if(currentViewUserId == pendingAttentionUserId)
    {
        ui->fansCountLabel->setText(intToString(otherUserInfo->followerCount));
        ui->attentionBtn->changeStatus(false);
    }
    pendingAttentionUserId.clear();
}

void MyselfWidget::newAttentionFailed()
{
    auto otherUserInfo = model::DataCenter::getInstance()->getOtherUserInfo();
    if(otherUserInfo != nullptr && otherUserInfo->userId == pendingAttentionUserId)
    {
        otherUserInfo->isFollowing = pendingAttentionStatus;
        if(currentViewUserId == pendingAttentionUserId)
            ui->attentionBtn->changeStatus(pendingAttentionStatus);
    }
    pendingAttentionUserId.clear();
    Toast::showMessage("关注失败");
}

void MyselfWidget::delAttentionFailed()
{
    auto otherUserInfo = model::DataCenter::getInstance()->getOtherUserInfo();
    if(otherUserInfo != nullptr && otherUserInfo->userId == pendingAttentionUserId)
    {
        otherUserInfo->isFollowing = pendingAttentionStatus;
        if(currentViewUserId == pendingAttentionUserId)
            ui->attentionBtn->changeStatus(pendingAttentionStatus);
    }
    pendingAttentionUserId.clear();
    Toast::showMessage("取消关注失败");
}


void MyselfWidget::deleteVideo(const QString &videoId)
{
    //删除不可恢复，先让用户确认
    ConfirmDialog confirm;
    confirm.setText("确定删除该视频吗？");
    confirm.exec();
    if(!confirm.IsConfirm())
        return;

    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->removeVideoAsync(videoId);
}

void MyselfWidget::clearVideoList()
{
    QLayoutItem* videoItem = nullptr;
    while((videoItem = ui->layout->takeAt(0))!=nullptr)
    {
        delete videoItem->widget();
        delete videoItem;
    }
}

void MyselfWidget::onAvatarBtnClicked()
{
    //获取文件路径
    QString filepath = QFileDialog::getOpenFileName(nullptr,"请上传头像图片","",tr("Images (*.jpg *.png *.jpeg)"));
    if(filepath.isEmpty())
        return;
    QFileInfo fileInfo(filepath);
    if(fileInfo.size() >= 1024*1024*5)
    {
        Toast::showMessage("头像大小不能超过5M");
        return;
    }
    LOG() << filepath;

    //读取文件
    QByteArray data=loadFileToByteArray(filepath);
    if(data.isEmpty())
    {
        LOG() << "文件读取失败";
        return;
    }
    //解析图片并设置头像
    //ui->avatarBtn->setIcon(makeRoundIcon(data,ui->avatarBtn->width()/2));

    //上传图片数据到服务器->获得图片fileId再发送setAvatar请求设置用户头像Id->使用用户头像Id发送获取用户头像请求->获取成功后设置头像
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->uploadPhotoAsync(data,ui->avatarBtn);
}

void MyselfWidget::onSettingBtnClicked()
{
    auto dataCenter = model::DataCenter::getInstance();
    ModifyMyselfDialog *dialog =new ModifyMyselfDialog(dataCenter->isPasswordSet());
    dialog->exec();
    dialog->deleteLater();
}

void MyselfWidget::onUploadVideoBtnClicked()
{
    //弹出打开文件对话框，让用户选择要上传的视频文件
    QString videoFilePath = QFileDialog::getOpenFileName(nullptr,"上传视频","",
                                                         tr("Videos (*.mp4 *.rmvb *.avi *.mov)"));
    if(videoFilePath.isEmpty())
    {
        LOG() <<"取消上传文件";
        return;
    }
    LOG() << videoFilePath;
    //视频大小限制，上限为4G
    QFileInfo fileInfo(videoFilePath);
    int64_t fileSize = fileInfo.size();
    if(fileSize > 4LL*1024*1024*1024){
        LOG()<<"视频文件必须小于4G";
        return;
    }

    //上传视频到服务器
    auto dataCenter =model::DataCenter::getInstance();
    dataCenter->uploadVideoAsync(videoFilePath);
    //通知主窗口切换到上传视频页面
    emit switchUploadVideoPage(videoFilePath);
}

void MyselfWidget::onNickNameBtnClicked()
{
    auto myselfInfo = model::DataCenter::getInstance()->getMyselfInfo();
    if(myselfInfo == nullptr)
        return;
    if(myselfInfo->isTempUser())
    {
        login->show();
    }
}

void MyselfWidget::onQuitBtnClicked()
{
    ConfirmDialog confirm;
    confirm.setText("确定退出登录吗？");
    confirm.exec();
    if(confirm.IsConfirm())
    {
        auto dataCenter = model::DataCenter::getInstance();
        dataCenter->logoutAsync();
    }
}

void MyselfWidget::logoutDone()
{
    login->reset();

    clearVideoList();
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->getUserVideoListPtr()->clearVideoList();

    //切换成临时用户
    dataCenter->buildTempUserInfo();
    loadMyselfInfo();

    //注意：管理员退出登录要隐藏管理页按钮
    MuzimiPlayer::getInstance()->showSystemPageBtn(false);
}

void MyselfWidget::setNicknameDone(const QString &nickname)
{
    //修改界面用户昵称
    if(currentViewUserId.isEmpty())
    {
        ui->nicknameBtn->setText(nickname);
        ui->nicknameBtn->adjustSize();
        const auto videoBoxes = ui->container->findChildren<VideoBox*>();
        for(VideoBox* videoBox : videoBoxes)
            videoBox->setNicknameOfVideoUser(nickname);
    }
    //修改dataCenter的用户昵称
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo == nullptr)
        return;

    myselfInfo->nickname = nickname;
    dataCenter->getUserVideoListPtr()->updateNickname(myselfInfo->userId, nickname);
    dataCenter->getVideoListPtr()->updateNickname(myselfInfo->userId, nickname);
    dataCenter->getCheckVideoListPtr()->updateNickname(myselfInfo->userId, nickname);
}

void MyselfWidget::onAttentionBtnClicked()
{
    //临时用户不能关注
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo == nullptr)
        return;
    if(myselfInfo->isTempUser())
    {
        Toast::showMessage("请先登录，才能关注用户",login);
        return;
    }

    bool isAttentioned = ui->attentionBtn->isAttentioned();
    pendingAttentionUserId = currentViewUserId;
    pendingAttentionStatus = isAttentioned;
    isAttentioned = !isAttentioned;
    ui->attentionBtn->changeStatus(isAttentioned);

    if(isAttentioned) dataCenter->newAttentionAsync(currentViewUserId);
    else dataCenter->delAttentionAsync(currentViewUserId);
}

void MyselfWidget::getMyselfInfoDone()
{
    if(!currentViewUserId.isEmpty())
        return;

    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo == nullptr)
    {
        ui->attentionCountLabel->setText("0");
        ui->fansCountLabel->setText("0");
        ui->likeCountLabel->setText("0");
        ui->playCountLabel->setText("0");
        return;
    }
    //根据用户角色类型，确定界面显示的控件元素
    if(myselfInfo->isTempUser())
    {
        hideWidget(true);
        ui->avatarBtn->changeMode(false);
        ui->avatarBtn->setClickedStatus(false);
        ui->nicknameBtn->setText("点击登录");
        ui->nicknameBtn->setClickedStatus(true);
        ui->nicknameBtn->adjustSize();
        ui->avatarBtn->setIcon(QIcon(":/images/myself/defaultAvatar.png"));
        return;
    }
    else if(myselfInfo->isBUser())
    {
        //b端用户：显示管理员界面选项
        MuzimiPlayer* player = MuzimiPlayer::getInstance();
        player->showSystemPageBtn(true);
    }

    hideWidget(false);

    // 2. 界面更新
    // 设置昵称，根据昵称宽度调整设置按钮距离
    ui->nicknameBtn->setText(myselfInfo->nickname);
    ui->nicknameBtn->adjustSize();
    ui->nicknameBtn->setClickedStatus(false);
    // 根据昵称按钮文本长度移动设置按钮，即让设置按钮紧跟在昵称按钮之后
    QRect rect = ui->nicknameBtn->geometry();
    ui->settingBtn->move(rect.x() + rect.width() + 8, ui->settingBtn->geometry().y());
    // 设置数据
    ui->attentionCountLabel->setText(intToString2(myselfInfo->followedCount));
    ui->fansCountLabel->setText(intToString2(myselfInfo->followerCount));
    ui->likeCountLabel->setText(intToString2(myselfInfo->likeCount));
    ui->playCountLabel->setText(intToString2(myselfInfo->playCount));
    // 设置用户头像
    if(myselfInfo->avatarFileId.isEmpty()){
        ui->avatarBtn->setIcon(QIcon(":/images/myself/defaultAvatar.png"));
    }else{
        dataCenter->downloadPhotoAsync(myselfInfo->avatarFileId);
    }
    ui->attentionBtn->hide();
    ui->avatarBtn->changeMode(true);
    ui->avatarBtn->setClickedStatus(true);
    ui->myVideoLabel->setText("我的视频");
}

void MyselfWidget::getOtherUserInfoDone()
{
    auto dataCenter = model::DataCenter::getInstance();
    auto otherUserInfo = dataCenter->getOtherUserInfo();
    if(currentViewUserId.isEmpty() || otherUserInfo == nullptr || otherUserInfo->userId != currentViewUserId)
        return;

    // 1.界面控件显示/隐藏
    hideWidget(false);
    ui->settingBtn->hide();
    ui->quitBtn->hide();
    ui->uploadVideoBtn->hide();
    ui->attentionBtn->show();
    ui->avatarBtn->changeMode(false);
    ui->avatarBtn->setClickedStatus(false);
    ui->nicknameBtn->setClickedStatus(false);

    // 2.更新界面数据
    ui->nicknameBtn->setText(otherUserInfo->nickname);
    ui->attentionCountLabel->setText(intToString2(otherUserInfo->followedCount));
    ui->fansCountLabel->setText(intToString2(otherUserInfo->followerCount));
    ui->likeCountLabel->setText(intToString2(otherUserInfo->likeCount));
    ui->playCountLabel->setText(intToString2(otherUserInfo->playCount));
    ui->myVideoLabel->setText("Ta的视频");
    // 关注状态
    auto myselfInfo = dataCenter->getMyselfInfo();

    if(myselfInfo != nullptr && myselfInfo->userId == otherUserInfo->userId) ui->attentionBtn->hide();
    else {
        ui->attentionBtn->show();
        ui->attentionBtn->changeStatus(otherUserInfo->isFollowing);
    }


    // 3.更新用户头像
    if(otherUserInfo->avatarFileId.isEmpty()){
        ui->avatarBtn->setIcon(keepColorWhenDisabled(QIcon(":/images/myself/defaultAvatar.png"), ui->avatarBtn->iconSize()));
    }else{
        dataCenter->downloadPhotoAsync(otherUserInfo->avatarFileId);
    }
}

void MyselfWidget::getAvatarDone(const QString &photoFileId, QByteArray imageData)
{
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    //设置当前用户头像
    if(currentViewUserId.isEmpty() && myselfInfo != nullptr && photoFileId == myselfInfo->avatarFileId)
    {
        ui->avatarBtn->setIcon(makeRoundIcon(imageData,ui->avatarBtn->width()/2));
    }
    auto otherUserInfo = dataCenter->getOtherUserInfo();
    //设置其他用户头像
    if(!currentViewUserId.isEmpty() && otherUserInfo != nullptr
            && otherUserInfo->userId == currentViewUserId && photoFileId == otherUserInfo->avatarFileId)
    {
        ui->avatarBtn->setIcon(keepColorWhenDisabled(makeRoundIcon(imageData,ui->avatarBtn->width()/2), ui->avatarBtn->iconSize()));
    }
}

void MyselfWidget::uploadAvatarDone1(const QString &fileId,QWidget* who)
{
    if(who!=ui->avatarBtn)
        return;
    //拿到上传图片返回的fileId后把fileId设置到用户的头像的fileId
    auto dataCenter = model::DataCenter::getInstance();
    dataCenter->setAvatarAsync(fileId);
}

void MyselfWidget::uploadAvatarDone2()
{
    //重新通过用户头像fileId获取头像，头像获取成功后重新设置
    auto dataCenter = model::DataCenter::getInstance();
    auto myselfInfo = dataCenter->getMyselfInfo();
    if(myselfInfo != nullptr)
        dataCenter->downloadPhotoAsync(myselfInfo->avatarFileId);
}




////////////////////////////////////
//关注按钮
AttentionButton::AttentionButton(QWidget *parent)
    :RipplePushButton(parent)
{
    changeStatus(false);
}

void AttentionButton::changeStatus(bool isAttentioned)
{
    isAttentionedStatus = isAttentioned;

    //关注/已关注共用一套外观，只换文字
    this->setStyleSheet("#attentionBtn{"
                        "background-color:#4A7549;"
                        "border:none;"
                        "border-radius:19px;"
                        "font-family : 微软雅黑;"
                        "color : #FFFFFF;"
                        "font-size : 14px;}"
                        "#attentionBtn:hover{"
                        "background-color:#538452;}"
                        "#attentionBtn:pressed{"
                        "background-color:#3F643F;}");
    if (isAttentionedStatus) {
        this->setText("已关注");
        this->setIconSize(QSize(24, 24));
        this->setIcon(QIcon(":/images/myself/follow.png"));
    } else {
        this->setText("关注");
        this->setIcon(QIcon());
    }
}

bool AttentionButton::isAttentioned() const
{
    return isAttentionedStatus;
}
