#include "data.h"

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

void BarrageInfo::loadBarrageInfo(QJsonObject &barrageJson)
{
    barrageId = barrageJson["barrageId"].toString();
    userId = barrageJson["userId"].toString();
    text = barrageJson["barrageContent"].toString();
    playTime = barrageJson["barrageTime"].toInt();
}



}
