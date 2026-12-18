#ifndef DATA_H
#define DATA_H
#include <QHash>
#include <QMap>
#include <QJsonObject>

namespace model {

class KindAndTag
{
public:
    KindAndTag();
    const QList<QString> getAllKinds() const;
    const QList<QString> getTagsByKind(const QString& kind) const;
    const int getKindID(const QString& kind) const;
    const int getTagID(const QString &kind,const QString& tag) const;

private:
    QHash<QString,int> kindIds;
    QHash<QString,QHash<QString,int>> tagIds;
    static int id;
};


//////////////////////////////////////////////////////////////////////////
// 视频信息结构
//////////////////////////////////////////////////////////////////////////

// 视频状态
enum VideoStatus {
    noStatus = 0,      // 无状态
    waitForChecking,   // 待审核
    putaway,           // 审核通过 or 上架
    reject,            // 审核驳回
    discard            // 已下架
};

struct VideoInfo
{
    QString videoId;        // 视频Id
    QString userId;         // 用户Id
    QString userAvatarId;   // 用户图像Id
    QString nickName;       // 用户昵称
    QString videoFileId;    // 视频文件Id
    QString photoFileId;    // 视频封面Id
    int64_t likeCount = 0;      // 点赞量
    int64_t playCount = 0;      // 播放量
    int64_t videoSize = 0;      // 视频大小
    QString videoDesc;      // 视频描述信息
    QString videoTitle;     // 视频标题
    int64_t videoDuration = 0;  // 持续时长(毫秒)
    QString videoUpTime;    // 视频上传时间

    int videoStatus = noStatus;  // 视频状态
    QString checkerId;       // 审核者id
    QString checkerName;     // 审核者昵称
    QString checkerAvatar;   // 审核者用户头像id
    // 通过 JSON 对象加载视频信息
    void loadVideoInfo(const QJsonObject& jsonObj);
};

//////////////////////////////////////////////////////////////////////////
// 视频列表
//////////////////////////////////////////////////////////////////////////
class VideoList
{
public:
    VideoList();
    void setPageIndex(int index);
    int getPageIndex() const;

    //获取视频列表中：实际视频个数
    int getVideoCount()const;
    //设置/获取特定条件下(如分类)总视频个数
    void setVideoTotalCount(int TotalCount);
    int64_t getVideoTotalCount() const;

    void addVideo(const VideoInfo& videoInfo);
    const QList<VideoInfo> getVideoList() const;
    void clearVideoList();

    void increasePlayNum(const QString& videoId);
    void updataLikeNum(const QString& videoId,int64_t likeNum);
    //用户改昵称后，同步列表中该用户所有视频的昵称
    void updateNickname(const QString& userId,const QString& nickname);
    //修改视频审核信息
    void updateVideoCheckInfo(const QString& videoId,VideoStatus videoStatus,
                              const QString& nickname,const QString& checkerId,
                              const QString& checkerAvatarId);

    QList<VideoInfo> videoInfos;
    int pageIndex;
    int64_t videoTotalCount;
    const static int PAGE_COUNT = 20;
};

//////////////////////////////////////////////////////////////////////////
// 弹幕信息结构
//////////////////////////////////////////////////////////////////////////
class BarrageInfo
{
public:
    QString barrageId; // 弹幕id
    QString userId; // 发送弹幕用户
    int64_t playTime; // 发送弹幕时当前播放时间
    QString text; // 弹幕内容
    void loadBarrageInfo(QJsonObject& barrageJson);
};

//////////////////////////////////////////////////////////////////////////
// 用户信息结构
//////////////////////////////////////////////////////////////////////////
enum RoleType{
    SuperAdmin = 1, // 超级管理员
    Admin, // 普通管理员
    User, // 普通用户
    TempUser // 临时用户
};
enum IdentityType {
    CUser = 1,  // C端用户
    BUser       // B端用户
};

enum UserStatus{
    noUserStatus,
    Enabled,
    Disabled
};

class UserInfo
{
public:
    QString userId;            // 用户ID
    QString email;             // 邮箱
    QString nickname;          // 用户昵称
    QList<int> roleType;       // 角色类型
    QList<int> identityType;   // 身份类型：C端用户 或 B端用户
    int64_t likeCount = 0;         // 点赞量
    int64_t playCount = 0;         // 播放量
    int64_t followedCount = 0;     // 关注数
    int64_t followerCount = 0;     // 粉丝数量
    int userStatus = noUserStatus; // 用户状态
    bool isFollowing = false;      // 是否关注
    QString userMemo;          // 用户备注信息
    QString userCTime;         // 用户创建时间
    QString avatarFileId;      // 用户头像Id

    // 将JSON对象转换为UserInfo
    void loadUserInfo(const QJsonObject& jsonObj);
    // 检测用户是否为B端用户
    bool isBUser() const;
    // 检测用户是否为临时用户
    bool isTempUser() const;
    // 检测用户是否禁用
    bool isBanned() const;
    void buildTempUserInfo();
};


//////////////////////////////////////////////////////////////////////////
// 视频描述信息-新增视频接口
//////////////////////////////////////////////////////////////////////////
class VideoDesc {
public:
    QString videoFileId;        // 视频文件id
    QString photoFileId;        // 视频封面id
    QString videoTitle;         // 视频标题
    QString videoDesc;           // 视频描述
    QString kind;           // 视频分类
    QList<QString> tags;    // 视频标签
    int64_t duration;       // 视频持续时长(毫秒)
};


//////////////////////////////////////////////////////////////////////////
// 管理员信息结构
//////////////////////////////////////////////////////////////////////////
class AdminInfo {
public:
    QString userId;              // 用户Id
    QString email;               // 邮箱
    model::RoleType roleType = User;    // 用户角色
    QString nickName;            // 用户昵称
    UserStatus userStatus = noUserStatus; // 用户状态
    QString remark;              // 备注

    void loadAdminInfo(const QJsonObject& jsonObj);
};


class AdminList{
public:
    // 添加管理员
    void addAdminInfo(const AdminInfo& adminInfo);
    void setAdminStatus(const QString& userId,UserStatus userStatus);
    //编辑管理员昵称后同步列表缓存
    void updateNickname(const QString& userId,const QString& nickname);
    //清空列表和总数
    void clearAdminList();
    QList<AdminInfo> adminList; // 保存管理员信息
    int totalCount = 0; // 系统中包含的管理员总的个数
    const static int PAGE_COUNT = 20; //一页最多包含管理员数
};

} //end model

#endif // DATA_H
