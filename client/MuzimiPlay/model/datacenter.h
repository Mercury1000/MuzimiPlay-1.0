#ifndef DATACENTER_H
#define DATACENTER_H

#include <QObject>
#include "data.h"
#include "../netclient/netclient.h"
#define DATAFILE_NAME "/MuzimiPlay.json"

namespace model {
class DataCenter : public QObject
{
    Q_OBJECT
public:
    ~DataCenter();
    //初始化数据文件
    void initDataFile();
    //存储数据到文件
    void saveDataFile();
    //从文件加载到内存
    void loadDataFile();
    void setLoginSessionId(const QString &sessionId);
    void setVideoList(const QJsonObject &videoListJsonObj);
    void setUserVideoList(const QJsonObject &videoListJsonObj);
    void setCheckVideoList(const QJsonObject &videoListJsonObj);
    //获取 或 设置管理员列表
    void setAdminList(const QJsonObject& adminJson, bool isAdminStatus = true);
    void setBarrageData(const QJsonArray &barrageArray);
    void setMyselfInfo(const QJsonObject& myselfObj);
    void setOtherUserInfo(const QJsonObject& userObj);
    void setAvatarId(const QString& fileId);
    void buildTempUserInfo();
    void clearUserInfo();

    UserInfo* getMyselfInfo();
    UserInfo* getOtherUserInfo();
    const QString& getServerUrl() const;
    static DataCenter* getInstance();
    const KindAndTag* getKindAndTagPtr();
    VideoList* getVideoListPtr();
    VideoList* getUserVideoListPtr();
    VideoList* getCheckVideoListPtr();
    AdminList* getAdminList();
    const QString & getLoginSessionId() const;
    QMap<int64_t,QList<BarrageInfo>> &getBarrageData();

private:
    explicit DataCenter(QObject *parent = nullptr);
private:
    static DataCenter* instance;
    const QString SERVER_URL = "http://127.0.0.1:8000";
    KindAndTag* kindAndTag=nullptr;
    network::NetClient httpClient;
    //客户端的登录会话ID
    QString loginSessionId ="";
    VideoList* videoListPtr = nullptr;
    QMap<int64_t,QList<BarrageInfo>> barrages;
    //保存当前用户信息和其他用户的信息
    UserInfo* myselfInfo = nullptr;
    UserInfo* otherUserInfo = nullptr;
    //保存指定用户的视频列表 ： 我的、其他用户的
    VideoList* userVideoList = nullptr;
    //审核视频列表
    VideoList* checkVideoList = nullptr;
    //管理员列表
    AdminList* adminList = nullptr;

public:
    //定义所有异步请求方法
    void helloAsync();
    void loginTempUserAsync();
    void getAllVideoListAsync();
    void getAllVideoListInKindAsync(int kindId);
    void getAllVideoListInTagAsync(int tagId);
    void getAllVideoListSearchTextAsync(const QString& searchText);
    void uploadPhotoAsync(const QByteArray& imageData,QWidget* who);
    void downloadPhotoAsync(const QString& photoFileId);
    void uploadVideoAsync(const QString& videoFilePath);
    void downloadVideoAsync(const QString& videoFileId);
    void getVideoBarrageAsync(const QString& videoId);
    void setPlayNumberAsync(const QString& videoId);
    void setLikeNumberAsync(const QString& videoId);
    void getIsLikeVideoAsync(const QString& videoId);
    void uploadBarrageAsync(const QString& videoId,const BarrageInfo& barrageInfo);
    void getMyselfInfoAsync();
    void getOtherUserInfoAsync(const QString& userId);
    void setAvatarAsync(const QString& fileId);
    void getUserVideoListAsync(const QString& userId,int pageIndex,const QString&whichPage);
    void getStatusVideoListAsync(int videoStatus,int pageIndex);
    void removeVideoAsync(const QString& videoId);
    void newAttentionAsync(const QString& userId);
    void delAttentionAsync(const QString& userId);
    void getAuthCodeAsync(const QString& phoneNum);
    void loginWithMessageAsync(const QString& phoneNum,const QString& authCode,const QString& authCodeId);
    void loginWithPasswordAsync(const QString& phoneNum,const QString& password);
    void loginWithSessionIdAsync();
    void logoutAsync();
    void setPasswordAsync(const QString& password);
    void setNicknameAsync(const QString& nickname);
    void uploadVideoDescAsync(const VideoDesc& videoDesc);
    void checkVideoAsync(const QString& videoId,bool result);
    void putupVideoAsync(const QString& videoId);
    void putdownVideoAsync(const QString& videoId);
    void getAdminByPhoneAsync(const QString& phoneNumber);
    void getAdminListByStatusAsync(int pageIndex,UserStatus userStatus);
    void newAdminAsync(const model::AdminInfo& adminInfo);
    void editAdminAsync(const model::AdminInfo& adminInfo);
    void setAdminStatusAsync(const model::AdminInfo& adminInfo);
    void delAdminAsync(const QString& adminId);

signals:
    void HelloDone();
    void loginTempUserDone();
    void getAllVideoListDone();
    void getAllVideoListInKindDone();
    void getAllVideoListInTagDone();
    void getAllVideoListSearchTextDone();
    void downloadPhotoDone(const QString& photoFileId,QByteArray imageData);
    void downloadVideoDone(const QString& videoFileId,const QString& m3u8Path);
    void getVideoBarrageDone(const QString& videoId,bool isSucceess);
    void getIsLikeVideoDone(const QString& videoId,bool isLike);
    void getMyselfInfoDone();
    void getOtherUserInfoDone();
    void uploadPhotoDone(const QString& fileId,QWidget* who);
    void uploadVideoDone(const QString& fileId);
    void setAvatarDone();
    void getUserVideoListDone(const QString& userId,const QString&whichPage);
    void getStatusVideoListDone();
    void removeVideoDone(const QString& videoId);
    void newAttentionDone();
    void delAttentionDone();
    void getAuthCodeDone(const QString& codeId);
    void loginWithMessageDone(bool isSuccess,const QString& reason);
    void loginWithPasswordDone(bool isSuccess,const QString& reason);
    void loginWithSessionIdDone(bool isSuccess,const QString& reason,bool isTempUser);
    void logoutDone();
    void setNicknameDone(const QString& nickname);
    void uploadVideoDescDone();
    void checkVideoDone();
    void putupVideoDone();
    void putdownVideoDone();
    void getAdminByPhoneDone();
    void getAdminListByStatusDone();
    void newAdminDone();
    void editAdminDone();
    void setAdminStatusDone();
    void delAdminDone();
};

} //model end
#endif // DATACENTER_H
