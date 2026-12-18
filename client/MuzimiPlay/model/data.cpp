#include "data.h"
#include "QJsonArray"

namespace model {

int KindAndTag::id = 10000;
KindAndTag::KindAndTag()
{
    QList<QString> kinds = {"动漫", "美食", "游戏", "科技", "运动", "动物", "旅行", "电影"};
    QHash<QString,QList<QString>> kindtags = {
        {"动漫", {"校园","搞笑","原创","日常","热血","战斗","奇幻"}},
        {"美食", {"美食测评", "美食制作", "美食攻略", "美食记录", "探店", "水果", "海鲜"}},
        {"游戏", {"游戏攻略", "单机游戏", "电子竞技", "手机游戏", "网络游戏", "游戏赛事", "桌游棋牌"}},
        {"科技", {"数码", "软件应用", "智能家居", "手机", "电脑", "人工智能", "基础设施"}},
        {"运动", {"篮球", "足球", "乒乓球", "羽毛球", "健身", "竞技体育", "运动装备"}},
        {"动物", {"喵星人", "汪星人", "宠物知识", "动物资讯", "野生动物", "动物世界", "萌宠"}},
        {"旅行", {"旅游攻略", "旅行Vlog", "自驾游", "交通", "环球旅行", "露营", "野外生存"}},
        {"电影", {"电影解说", "电影推荐", "电影剪辑", "搞笑", "吐槽", "悬疑", "经典"}}
    };

    for(auto& kind:kinds)
    {
        kindIds.insert(kind,id++);
        auto tags  = kindtags[kind];
        QHash<QString,int> tagIdOfKind;
        for(auto& tag:tags)
        {
            tagIdOfKind.insert(tag,id++);
        }
        tagIds.insert(kind,tagIdOfKind);
    }

}

const QList<QString> KindAndTag::getAllKinds() const
{
    return kindIds.keys();
}

const QList<QString> KindAndTag::getTagsByKind(const QString &kind) const
{
    return tagIds[kind].keys();
}

const int KindAndTag::getKindID(const QString &kind) const
{
    return kindIds[kind];
}

const int KindAndTag::getTagID(const QString &kind,const QString &tag) const
{
    return tagIds[kind][tag];
}

void VideoInfo::loadVideoInfo(const QJsonObject &jsonObj)
{
    videoId = jsonObj.value("videoId").toString();
    userId = jsonObj.value("userId").toString();
    userAvatarId = jsonObj.value("userAvatarId").toString();
    nickName = jsonObj.value("nickname").toString();
    videoFileId = jsonObj.value("videoFileId").toString();
    photoFileId = jsonObj.value("photoFileId").toString();
    likeCount = jsonObj.value("likeCount").toInteger();
    playCount = jsonObj.value("playCount").toInteger();
    videoSize = jsonObj.value("videoSize").toInteger();
    videoDesc = jsonObj.value("videoDesc").toString();
    videoTitle = jsonObj.value("videoTitle").toString();
    videoDuration = jsonObj.value("videoDuration").toInteger();
    videoUpTime = jsonObj.value("videoUpTime").toString();

    videoStatus = jsonObj.value("videoStatus").toInt();
    checkerId = jsonObj.value("checkerId").toString();
    checkerName = jsonObj.value("checkerName").toString();
    checkerAvatar = jsonObj.value("checkerAvatar").toString();
}

VideoList::VideoList()
    :pageIndex(1)
    ,videoTotalCount(0)
{}

void VideoList::setPageIndex(int index)
{
    pageIndex = index;
}

int VideoList::getPageIndex() const
{
    return pageIndex;
}

int VideoList::getVideoCount() const
{
    return videoInfos.size();
}

void VideoList::setVideoTotalCount(int TotalCount)
{
    videoTotalCount = TotalCount;
}

int64_t VideoList::getVideoTotalCount() const
{
    return videoTotalCount;
}

void VideoList::addVideo(const VideoInfo &videoInfo)
{
    videoInfos.append(videoInfo);
}

const QList<VideoInfo> VideoList::getVideoList() const
{
    return videoInfos;
}

void VideoList::clearVideoList()
{
    videoInfos.clear();
    pageIndex = 1;
    videoTotalCount = 0;
}

void VideoList::increasePlayNum(const QString &videoId)
{
    for(auto& videoInfo:videoInfos)
    {
        if(videoInfo.videoId == videoId)
        {
            videoInfo.playCount++;
        }
    }
}

void VideoList::updataLikeNum(const QString &videoId, int64_t likeNum)
{
    for(auto& videoInfo:videoInfos)
    {
        if(videoInfo.videoId == videoId)
        {
            videoInfo.likeCount = likeNum;
        }
    }
}

void VideoList::updateVideoCheckInfo(const QString &videoId, VideoStatus videoStatus,
                                     const QString &nickname, const QString &checkerId,
                                     const QString &checkerAvatarId)
{
    for(auto& videoInfo : videoInfos)
    {
        if(videoInfo.videoId == videoId)
        {
            videoInfo.videoStatus = videoStatus;
            videoInfo.checkerId = checkerId;
            videoInfo.checkerName = nickname;
            videoInfo.checkerAvatar = checkerAvatarId;
            return;
        }
    }
}

void VideoList::updateNickname(const QString &userId, const QString &nickname)
{
    for(auto& videoInfo : videoInfos)
    {
        if(videoInfo.userId == userId)
            videoInfo.nickName = nickname;
    }
}

void BarrageInfo::loadBarrageInfo(QJsonObject &barrageJson)
{
    barrageId = barrageJson["barrageId"].toString();
    userId = barrageJson["userId"].toString();
    text = barrageJson["barrageContent"].toString();
    playTime = barrageJson["barrageTime"].toInt();
}

void UserInfo::loadUserInfo(const QJsonObject &jsonObj)
{
    userId = jsonObj["userId"].toString();
    email = jsonObj["email"].toString();
    nickname = jsonObj["nickname"].toString();

    // 角色类型：超级管理员-1、普通管理员-2、普通用户-3，临时用户-4
    roleType.clear();
    identityType.clear();
    QJsonArray roleTypeArray = jsonObj["roleType"].toArray();
    for (int i = 0; i < roleTypeArray.count(); ++i) {
        roleType.append(roleTypeArray[i].toInteger());
    }

    // 身份类型：C端用户 B端用户
    QJsonArray identityTypeArray = jsonObj["identityType"].toArray();
    for (int i = 0; i < identityTypeArray.count(); ++i) {
        identityType.append(identityTypeArray[i].toInteger());
    }

    likeCount = jsonObj["likeCount"].toInteger();
    playCount = jsonObj["playCount"].toInteger();
    followedCount = jsonObj["followedCount"].toInteger();
    followerCount = jsonObj["followerCount"].toInteger();
    userStatus = jsonObj["userStatus"].toInteger();
    isFollowing = jsonObj["isFollowing"].toBool();
    userMemo = jsonObj["userMemo"].toString();
    userCTime = jsonObj["userCTime"].toString();
    avatarFileId = jsonObj["avatarFileId"].toString();
}

bool UserInfo::isBUser() const
{
    for(auto idType : identityType){
        if(2 == idType){
            return true;
        }
    }
    return false;
}

bool UserInfo::isTempUser() const
{
    for(auto role : roleType){
        if(role == TempUser){
            return true;
        }
    }
    return false;
}

bool UserInfo::isBanned() const
{
    //只有明确标记为禁用才算被禁，0-无状态不代表禁用
    return UserStatus::Disabled == userStatus;
}

void UserInfo::buildTempUserInfo()
{
    userId = "";          // 用户ID
    email = "";           // 邮箱
    nickname = "";        // 用户昵称
    roleType.clear();
    identityType.clear();
    roleType.append(TempUser);
    identityType.append(CUser);
    likeCount = 0;        // 点赞量
    playCount = 0;        // 播放量
    followedCount = 0;    // 关注数
    followerCount = 0;    // 粉丝数量
    userStatus = 0;       // 用户状态
    isFollowing = false;  // 是否关注
    userMemo = "";        // 用户备注信息
    userCTime = "";       // 用户创建时间
    avatarFileId = "";    // 用户头像Id
}

void AdminInfo::loadAdminInfo(const QJsonObject &jsonObj)
{
    userId = jsonObj["userId"].toString();
    nickName = jsonObj["nickname"].toString();
    roleType = static_cast<RoleType>(jsonObj["roleType"].toInt());
    email = jsonObj["email"].toString();
    userStatus = static_cast<UserStatus>(jsonObj["userStatus"].toInt());
    remark = jsonObj["userMemo"].toString();
}
void AdminList::addAdminInfo(const AdminInfo &adminInfo)
{
    adminList.append(adminInfo);
}

void AdminList::setAdminStatus(const QString &userId, UserStatus userStatus)
{
    for(auto& admin:adminList)
    {
        if(userId == admin.userId)
            admin.userStatus = userStatus;
    }
}

void AdminList::updateNickname(const QString &userId, const QString &nickname)
{
    for(auto& admin : adminList)
    {
        if(admin.userId == userId)
        {
            admin.nickName = nickname;
            return;
        }
    }
}

void AdminList::clearAdminList()
{
    adminList.clear();
    totalCount = 0;
}
}
