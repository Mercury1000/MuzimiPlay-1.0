#ifndef DATACENTER_H
#define DATACENTER_H

#include <QObject>
#include "data.h"
#include "../netclient/netclient.h"
#define DATAFILE_NAME "/MuzimiPlay.json"
//播放记录最多保留的条数，超出按最近更新时间淘汰最旧的
#define MAX_PLAY_RECORDS 500

namespace model {

//单个视频的播放记录：下次打开同一视频时恢复进度和画面方向
struct PlayRecord
{
    double pos = 0;        //上次播放到的位置（秒）
    int rotateDeg = 0;     //画面旋转角度：0/90/180/270
    qint64 updateTime = 0; //最近更新时间（秒级时间戳），用于淘汰旧记录
};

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
    //记录当前用户已设置过密码，并写入本地数据文件
    void markPasswordSet();
    //当前用户是否已设置过密码
    bool isPasswordSet() const;
    //当前是否已登录：有会话且不是临时用户（登出后服务端会把会话置为未登录，客户端降级为临时用户）
    bool isLoggedIn() const;
    //读取指定视频的播放记录；没有记录返回 false
    bool getPlayRecord(const QString& videoId, PlayRecord& record) const;
    //更新指定视频的播放记录（只写内存，saveDataFile 时才落盘）
    void setPlayRecord(const QString& videoId, double pos, int rotateDeg);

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
    //从exe所在目录的config.ini读取ip和端口，拼出服务器地址
    QString loadServerUrl() const;
private:
    static DataCenter* instance;
    const QString SERVER_URL;
    KindAndTag* kindAndTag=nullptr;
    network::NetClient httpClient;
    //客户端的登录会话ID
    QString loginSessionId ="";
    //已设置过密码的用户ID，用于重启后仍能显示已设置密码
    QString passwordSetUserId;
    //各视频的播放记录（进度 + 旋转角度），key 为 videoId
    QMap<QString, PlayRecord> playRecords;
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
    void getUserVideoListAsync(const QString& userId,int pageIndex,VideoStatus videoStatus,const QString&whichPage);
    void getStatusVideoListAsync(int videoStatus,int pageIndex);
    void removeVideoAsync(const QString& videoId);
    void newAttentionAsync(const QString& userId);
    void delAttentionAsync(const QString& userId);
    void getAuthCodeAsync(const QString& email);
    void loginWithEmailAsync(const QString& email,const QString& authCode,const QString& authCodeId);
    void loginWithPasswordAsync(const QString& userName,const QString& password);
    void loginWithSessionIdAsync();
    void logoutAsync();
    void setPasswordAsync(const QString& password);
    void setNicknameAsync(const QString& nickname);
    void uploadVideoDescAsync(const VideoDesc& videoDesc);
    void checkVideoAsync(const QString& videoId,bool result);
    void putupVideoAsync(const QString& videoId);
    void putdownVideoAsync(const QString& videoId);
    void getAdminInfoByEmailAsync(const QString& email);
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
    void loginWithEmailDone(bool isSuccess,const QString& reason);
    void loginWithPasswordDone(bool isSuccess,const QString& reason);
    void loginWithSessionIdDone(bool isSuccess,const QString& reason,bool isTempUser,int errorCode);
    void logoutDone();
    void setNicknameDone(const QString& nickname);
    //修改昵称失败（如昵称重复），reason 为失败原因
    void setNicknameFailed(const QString& reason);
    void setPasswordDone();
    void uploadVideoDescDone();
    void uploadVideoDescFailed();
    void uploadVideoFailed();
    void uploadPhotoFailed(QWidget* who);
    void checkVideoDone();
    void checkVideoFailed();
    void putupVideoDone();
    void putupVideoFailed();
    void putdownVideoDone();
    void putdownVideoFailed();
    void getAdminInfoByEmailDone();
    void getAdminInfoByEmailFailed();
    void getAdminListByStatusDone();
    void getAdminListByStatusFailed();
    //首页视频列表（全部/分类/标签/搜索）请求失败，用于分页状态回滚
    void getVideoListFailed();
    void getUserVideoListFailed(const QString& whichPage);
    void getStatusVideoListFailed();
    //关注/取关失败，用于界面状态回滚
    void newAttentionFailed();
    void delAttentionFailed();
    //管理员启用/禁用失败
    void setAdminStatusFailed();
    void newAdminDone();
    void editAdminDone();
    void setAdminStatusDone();
    void delAdminDone();
};

} //model end
#endif // DATACENTER_H
