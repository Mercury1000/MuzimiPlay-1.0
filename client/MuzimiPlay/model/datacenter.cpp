#include "datacenter.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include "util.h"

namespace model
{
    DataCenter *DataCenter::instance = nullptr;
    DataCenter::~DataCenter()
    {
        saveDataFile();
        delete kindAndTag;
        delete videoListPtr;
        delete myselfInfo;
        delete otherUserInfo;
    }

    void DataCenter::initDataFile()
    {
        //构建文件保存路径,保存至系统 Appdata目录
        QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString filePath = basePath + DATAFILE_NAME;

        //检测路径是否存在
        QDir dir(basePath);
        if(!dir.exists(basePath))
            dir.mkpath(basePath);

        QFile file(filePath);
        if(!file.open(QIODevice::WriteOnly|QIODevice::Text))
        {
            LOG() << "打开文件失败：" << file.errorString();
            return;
        }

        //写入一些初始数据
        QString data = "{\n\n}";
        file.write(data.toUtf8());
        file.close();
    }

    void DataCenter::saveDataFile()
    {
        QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString filePath = basePath + DATAFILE_NAME;

        QFile file(filePath);
        if(!file.open(QIODevice::WriteOnly|QIODevice::Text))
        {
            LOG() << "打开文件失败：" << file.errorString();
            return;
        }

        //将要写入的数据序列化成JSON字符串
        QJsonObject jsonObj;
        // sessionId
        jsonObj["loginSessionId"] = loginSessionId;
        // 用户类型信息：用户类型 和 用户身份
        QJsonArray roleTypeArr;
        for(auto& roleType:myselfInfo->roleType)
        {
            roleTypeArr.append(roleType);
        }
        jsonObj["roleType"] = roleTypeArr;

        QJsonArray identityTypeArr;
        for(auto& identityType:myselfInfo->identityType)
        {
            identityTypeArr.append(identityType);
        }
        jsonObj["identityType"] = identityTypeArr;

        QJsonDocument jsonDoc(jsonObj);
        QString data = jsonDoc.toJson();
        file.write(data.toUtf8());
        file.close();
    }

    void DataCenter::loadDataFile()
    {
        QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QString filePath = basePath + DATAFILE_NAME;
        LOG() << filePath;

        //检测文件是否存在，不存在则创建初始文件
        QFileInfo fileInfo(filePath);
        if(!fileInfo.exists())
            initDataFile();

        QFile file(filePath);
        if(!file.open(QIODevice::ReadOnly|QIODevice::Text))
        {
            LOG() << "打开文件失败：" << file.errorString();
            return;
        }

        QByteArray data = file.readAll();
        QJsonDocument jsonDoc = QJsonDocument::fromJson(data);
        if(jsonDoc.isNull())
        {
            LOG() << "解析JSON文件失败！文件JSON格式错误！";
            return;
        }

        QJsonObject jsonObj = jsonDoc.object();
        loginSessionId = jsonObj["loginSessionId"].toString();
        if(nullptr == myselfInfo)
            myselfInfo = new UserInfo();

        myselfInfo->roleType.clear();
        myselfInfo->identityType.clear();

        QJsonArray roleTypeArr=jsonObj["roleType"].toArray();
        for(int i=0;i<roleTypeArr.size();i++)
        {
            myselfInfo->roleType.append(roleTypeArr[i].toInt());
        }

        QJsonArray identityTypeArr=jsonObj["identityType"].toArray();
        for(int i=0;i<identityTypeArr.size();i++)
        {
            myselfInfo->identityType.append(identityTypeArr[i].toInt());
        }
    }

    const QString &DataCenter::getServerUrl() const
    {
        return SERVER_URL;
    }

DataCenter *DataCenter::getInstance()
    {
        if(instance==nullptr)
        {
            instance = new DataCenter();
        }
        return instance;
    }

    const KindAndTag *DataCenter::getKindAndTagPtr()
    {
        if(kindAndTag==nullptr)
            kindAndTag = new KindAndTag();
        return kindAndTag;
    }

    void DataCenter::setLoginSessionId(const QString &sessionId)
    {
        loginSessionId = sessionId;
    }

    const QString &DataCenter::getLoginSessionId() const
    {
        return loginSessionId;
    }

    QMap<int64_t, QList<BarrageInfo> > &DataCenter::getBarrageData()
    {
        return barrages;
    }

    void DataCenter::setVideoList(const QJsonObject &videoListJsonObj)
    {
        // 保证videoList对象先构造了
        getVideoListPtr();

        QJsonArray videoListArray = videoListJsonObj["videoList"].toArray();
        for(int i=0; i<videoListArray.size(); ++i)
        {
            QJsonObject videoInfoObj = videoListArray[i].toObject();
            VideoInfo videoInfo;
            videoInfo.loadVideoInfo(videoInfoObj);
            videoListPtr->addVideo(videoInfo);
        }
        videoListPtr->setVideoTotalCount(videoListJsonObj["totalCount"].toInteger());
    }

    void DataCenter::setUserVideoList(const QJsonObject &videoListJsonObj)
    {
        // 保证UserVideoList对象先构造了
        getUserVideoListPtr();

        QJsonArray videoListArray = videoListJsonObj["videoList"].toArray();
        for(int i=0; i<videoListArray.size(); ++i)
        {
            QJsonObject videoInfoObj = videoListArray[i].toObject();
            VideoInfo videoInfo;
            videoInfo.loadVideoInfo(videoInfoObj);
            userVideoList->addVideo(videoInfo);
        }
        userVideoList->setVideoTotalCount(videoListJsonObj["totalCount"].toInteger());
    }

    void DataCenter::setCheckVideoList(const QJsonObject &videoListJsonObj)
    {
        // 保证CheckVideoList对象先构造了
        getCheckVideoListPtr();
        //审核页只缓存一页，每次响应整体替换
        checkVideoList->clearVideoList();

        QJsonArray videoListArray = videoListJsonObj["videoList"].toArray();
        for(int i=0; i<videoListArray.size(); ++i)
        {
            QJsonObject videoInfoObj = videoListArray[i].toObject();
            VideoInfo videoInfo;
            videoInfo.loadVideoInfo(videoInfoObj);
            checkVideoList->addVideo(videoInfo);
        }
        checkVideoList->setVideoTotalCount(videoListJsonObj["totalCount"].toInteger());
    }

    void DataCenter::setAdminList(const QJsonObject &adminJson, bool isAdminStatus)
    {
        getAdminList();

        if(isAdminStatus)
        {
            //通过状态获取的管理员列表
            adminList->totalCount = adminJson["totalCount"].toInt();

            QJsonArray adminListArray = adminJson["userList"].toArray();
            for(int i=0; i<adminListArray.size(); ++i)
            {
                AdminInfo adminInfo;
                adminInfo.loadAdminInfo(adminListArray[i].toObject());
                adminList->addAdminInfo(adminInfo);
            }
        }
        else
        {
            //通过手机号获取的单个管理员信息
            AdminInfo adminInfo;
            adminInfo.loadAdminInfo(adminJson["userInfo"].toObject());
            adminList->addAdminInfo(adminInfo);
            adminList->totalCount = 1;
        }
    }

    void DataCenter::setBarrageData(const QJsonArray &barrageArray)
    {
        //清空之前视频的弹幕数据
        barrages.clear();

        //重新添加当前视频的弹幕数据
        QList<BarrageInfo> timeBarrages;
        for(int i=0; i<barrageArray.size(); ++i)
        {
            QJsonObject barrageInfoObj = barrageArray[i].toObject();
            BarrageInfo barrageInfo;
            barrageInfo.loadBarrageInfo(barrageInfoObj);

            //timeBarrages放的是相同播放时间的弹幕
            if(!timeBarrages.empty()&& timeBarrages[0].playTime!= barrageInfo.playTime)
            {
                barrages.insert(timeBarrages[0].playTime,timeBarrages);
                timeBarrages.clear();
            }
            timeBarrages.append(barrageInfo);
        }
        //最后一个时间点的弹幕还没有保存
        if(!timeBarrages.isEmpty())
        {
            barrages.insert(timeBarrages[0].playTime,timeBarrages);
        }
    }

    void DataCenter::setMyselfInfo(const QJsonObject &myselfObj)
    {
        if(nullptr == myselfInfo)
            myselfInfo = new UserInfo();

        myselfInfo->loadUserInfo(myselfObj);
    }

    void DataCenter::setOtherUserInfo(const QJsonObject &userObj)
    {
        if(nullptr == otherUserInfo)
            otherUserInfo = new UserInfo();

        otherUserInfo->loadUserInfo(userObj);
    }

    void DataCenter::setAvatarId(const QString &fileId)
    {
        myselfInfo->avatarFileId = fileId;
    }

    void DataCenter::buildTempUserInfo()
    {
        if(nullptr==myselfInfo)
        {
            myselfInfo = new UserInfo();
        }
        //临时用户信息只能本地构建，无法与服务器交互
        myselfInfo->buildTempUserInfo();
    }

    void DataCenter::clearUserInfo()
    {
        if(myselfInfo!=nullptr)
        {
            delete myselfInfo;
            myselfInfo = nullptr;
        }
    }

    UserInfo *DataCenter::getMyselfInfo()
    {
        return myselfInfo;
    }

    UserInfo *DataCenter::getOtherUserInfo()
    {
        return otherUserInfo;
    }

    VideoList *DataCenter::getVideoListPtr()
    {
        if(nullptr==videoListPtr)
            videoListPtr = new VideoList();
        return videoListPtr;
    }

    VideoList *DataCenter::getUserVideoListPtr()
    {
        if(nullptr==userVideoList)
            userVideoList = new VideoList();
        return userVideoList;
    }

    VideoList *DataCenter::getCheckVideoListPtr()
    {
        if(nullptr==checkVideoList)
            checkVideoList = new VideoList();
        return checkVideoList;
    }

    AdminList *DataCenter::getAdminList()
    {
        if(nullptr==adminList)
            adminList = new AdminList();
        return adminList;
    }

    DataCenter::DataCenter(QObject *parent)
        : QObject{parent}
        , httpClient(this)
    {
        loadDataFile();
    }

    void DataCenter::helloAsync()
    {
        httpClient.hello();
    }

    void DataCenter::loginTempUserAsync()
    {
        httpClient.loginTempUser();
    }

    void DataCenter::getAllVideoListAsync()
    {
        httpClient.getAllVideoList();
    }

    void DataCenter::getAllVideoListInKindAsync(int kindId)
    {
        httpClient.getAllVideoListInKind(kindId);
    }

    void DataCenter::getAllVideoListInTagAsync(int tagId)
    {
        httpClient.getAllVideoListInTag(tagId);
    }

    void DataCenter::getAllVideoListSearchTextAsync(const QString &searchText)
    {
        httpClient.getAllVideoListSearchText(searchText);
    }

    void DataCenter::downloadPhotoAsync(const QString &photoFileId)
    {
        httpClient.downloadPhoto(photoFileId);
    }

    void DataCenter::uploadVideoAsync(const QString &videoPath)
    {
        httpClient.uploadVideo(videoPath);
    }

    void DataCenter::downloadVideoAsync(const QString &videoFileId)
    {
        httpClient.downloadVideo(videoFileId);
    }

    void DataCenter::getVideoBarrageAsync(const QString &videoId)
    {
        httpClient.getVideoBarrage(videoId);
    }

    void DataCenter::setPlayNumberAsync(const QString &videoId)
    {
        httpClient.setPlayNumber(videoId);
    }

    void DataCenter::setLikeNumberAsync(const QString &videoId)
    {
        httpClient.setLikeNumber(videoId);
    }

    void DataCenter::getIsLikeVideoAsync(const QString &videoId)
    {
        httpClient.getIsLikeVideo(videoId);
    }

    void DataCenter::uploadBarrageAsync(const QString &videoId, const BarrageInfo &barrageInfo)
    {
        httpClient.uploadBarrage(videoId,barrageInfo);
    }

    void DataCenter::getMyselfInfoAsync()
    {
        httpClient.getUserInfo("");
    }

    void DataCenter::getOtherUserInfoAsync(const QString &userId)
    {
        httpClient.getUserInfo(userId);
    }

    void DataCenter::uploadPhotoAsync(const QByteArray &imageData,QWidget* who)
    {
        httpClient.uploadPhoto(imageData,who);
    }

    void DataCenter::setAvatarAsync(const QString &userId)
    {
        httpClient.setAvatar(userId);
    }

    void DataCenter::getUserVideoListAsync(const QString &userId, int pageIndex,const QString&whichPage)
    {
        httpClient.getUserVideoList(userId,pageIndex,whichPage);
    }

    void DataCenter::getStatusVideoListAsync(int videoStatus, int pageIndex)
    {
        httpClient.getStatusVideoList(videoStatus,pageIndex);
    }

    void DataCenter::removeVideoAsync(const QString &videoId)
    {
        httpClient.removeVideo(videoId);
    }

    void DataCenter::newAttentionAsync(const QString &userId)
    {
        httpClient.newAttention(userId);
    }

    void DataCenter::delAttentionAsync(const QString &userId)
    {
        httpClient.delAttention(userId);
    }

    void DataCenter::getAuthCodeAsync(const QString &phoneNum)
    {
        httpClient.getAuthCode(phoneNum);
    }

    void DataCenter::loginWithMessageAsync(const QString &phoneNum, const QString &authCode, const QString &authCodeId)
    {
        httpClient.loginWithMessage(phoneNum,authCode,authCodeId);
    }

    void DataCenter::loginWithPasswordAsync(const QString &phoneNum, const QString &password)
    {
        httpClient.loginWithPassword(phoneNum,password);
    }

    void DataCenter::loginWithSessionIdAsync()
    {
        httpClient.loginWithSessionId(loginSessionId);
    }

    void DataCenter::logoutAsync()
    {
        httpClient.logout();
    }

    void DataCenter::setPasswordAsync(const QString &password)
    {
        httpClient.setPassword(password);
    }

    void DataCenter::setNicknameAsync(const QString &nickname)
    {
        httpClient.setNickname(nickname);
    }

    void DataCenter::uploadVideoDescAsync(const VideoDesc &videoDesc)
    {
        httpClient.uploadVideoDesc(videoDesc);
    }

    void DataCenter::checkVideoAsync(const QString &videoId, bool result)
    {
        httpClient.checkVideo(videoId,result);
    }

    void DataCenter::putupVideoAsync(const QString &videoId)
    {
        httpClient.putupVideo(videoId);
    }

    void DataCenter::putdownVideoAsync(const QString &videoId)
    {
        httpClient.putdownVideo(videoId);
    }

    void DataCenter::getAdminByPhoneAsync(const QString &phoneNumber)
    {
        httpClient.getAdminByPhone(phoneNumber);
    }

    void DataCenter::getAdminListByStatusAsync(int pageIndex, UserStatus userStatus)
    {
        httpClient.getAdminListByStatus(pageIndex,userStatus);
    }

    void DataCenter::newAdminAsync(const AdminInfo &adminInfo)
    {
        httpClient.newAdmin(adminInfo);
    }

    void DataCenter::editAdminAsync(const AdminInfo &adminInfo)
    {
        httpClient.editAdmin(adminInfo);
    }

    void DataCenter::setAdminStatusAsync(const AdminInfo &adminInfo)
    {
        httpClient.setAdminStatus(adminInfo);
    }

    void DataCenter::delAdminAsync(const QString &adminId)
    {
        httpClient.delAdmin(adminId);
    }

}
