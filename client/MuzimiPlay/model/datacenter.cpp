#include "datacenter.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QSettings>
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
        delete userVideoList;
        delete checkVideoList;
        delete adminList;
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
        //已设置过密码的用户ID
        jsonObj["passwordSetUserId"] = passwordSetUserId;
        //各视频的播放记录：进度(秒) + 旋转角度
        QJsonObject recordObj;
        for(auto it = playRecords.begin(); it != playRecords.end(); ++it)
        {
            QJsonObject one;
            one["pos"] = it.value().pos;
            one["rotate"] = it.value().rotateDeg;
            one["updateTime"] = it.value().updateTime;
            recordObj[it.key()] = one;
        }
        jsonObj["playRecords"] = recordObj;
        // 用户类型信息：用户类型 和 用户身份
        //登录成功到资料拉取完成之间 myselfInfo 为空，此时退出不能直接解引用
        if(myselfInfo == nullptr)
        {
            QJsonDocument jsonDoc(jsonObj);
            file.write(jsonDoc.toJson());
            file.close();
            return;
        }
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
        passwordSetUserId = jsonObj["passwordSetUserId"].toString();

        //各视频的播放记录：进度 + 旋转角度
        playRecords.clear();
        QJsonObject recordObj = jsonObj["playRecords"].toObject();
        for(auto it = recordObj.begin(); it != recordObj.end(); ++it)
        {
            QJsonObject one = it.value().toObject();
            PlayRecord record;
            record.pos = one["pos"].toDouble();
            record.rotateDeg = one["rotate"].toInt();
            record.updateTime = (qint64)one["updateTime"].toDouble();
            playRecords.insert(it.key(), record);
        }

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

    QString DataCenter::loadServerUrl() const
    {
        //配置文件保存在exe所在目录
        QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
        QSettings settings(configPath, QSettings::IniFormat);

        QString ip = settings.value("server/ip", "192.168.77.151").toString();
        int port = settings.value("server/port", 9000).toInt();

        QString serverUrl = QString("http://%1:%2").arg(ip).arg(port);
        LOG() << "配置文件：" << configPath << " 服务器地址：" << serverUrl;
        return serverUrl;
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
            //通过邮箱获取的单个管理员信息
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

        //按播放时间逐条追加：服务端不保证按时间排序，分组合并再 insert 会丢乱序弹幕
        for(int i=0; i<barrageArray.size(); ++i)
        {
            QJsonObject barrageInfoObj = barrageArray[i].toObject();
            BarrageInfo barrageInfo;
            barrageInfo.loadBarrageInfo(barrageInfoObj);
            barrages[barrageInfo.playTime].append(barrageInfo);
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
        if(myselfInfo != nullptr)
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

    void DataCenter::markPasswordSet()
    {
        if(myselfInfo == nullptr)
            return;
        passwordSetUserId = myselfInfo->userId;
        saveDataFile();
    }

    bool DataCenter::isPasswordSet() const
    {
        return myselfInfo != nullptr && !passwordSetUserId.isEmpty()
               && passwordSetUserId == myselfInfo->userId;
    }

    bool DataCenter::isLoggedIn() const
    {
        //没有会话ID一定未登录
        if(loginSessionId.isEmpty())
            return false;
        //myselfInfo 为空说明刚登录成功、资料还没拉回来，此时按已登录处理，不能拦请求
        return myselfInfo == nullptr || !myselfInfo->isTempUser();
    }

    bool DataCenter::getPlayRecord(const QString &videoId, PlayRecord &record) const
    {
        auto it = playRecords.constFind(videoId);
        if(it == playRecords.constEnd())
            return false;
        record = it.value();
        return true;
    }

    void DataCenter::setPlayRecord(const QString &videoId, double pos, int rotateDeg)
    {
        if(videoId.isEmpty())
            return;

        PlayRecord record;
        record.pos = pos < 0 ? 0 : pos;
        //mpv 的 video-rotate 只支持 0/90/180/270，存之前先归一
        int deg = ((rotateDeg % 360) + 360) % 360;
        record.rotateDeg = (deg == 90 || deg == 180 || deg == 270) ? deg : 0;
        record.updateTime = QDateTime::currentSecsSinceEpoch();
        playRecords.insert(videoId, record);

        //播放记录只留最近 MAX_PLAY_RECORDS 条，旧的按更新时间淘汰，避免数据文件无限膨胀
        while(playRecords.size() > MAX_PLAY_RECORDS)
        {
            auto oldest = playRecords.begin();
            for(auto it = playRecords.begin(); it != playRecords.end(); ++it)
            {
                if(it.value().updateTime < oldest.value().updateTime)
                    oldest = it;
            }
            playRecords.erase(oldest);
        }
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
        , SERVER_URL(loadServerUrl())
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

    void DataCenter::getUserVideoListAsync(const QString &userId, int pageIndex,VideoStatus videoStatus,const QString&whichPage)
    {
        httpClient.getUserVideoList(userId,pageIndex,videoStatus,whichPage);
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

    void DataCenter::getAuthCodeAsync(const QString &email)
    {
        httpClient.getAuthCode(email);
    }

    void DataCenter::loginWithEmailAsync(const QString &email, const QString &authCode, const QString &authCodeId)
    {
        httpClient.loginWithEmail(email,authCode,authCodeId);
    }

    void DataCenter::loginWithPasswordAsync(const QString &userName, const QString &password)
    {
        httpClient.loginWithPassword(userName,password);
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

    void DataCenter::getAdminInfoByEmailAsync(const QString &email)
    {
        httpClient.getAdminInfoByEmail(email);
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
