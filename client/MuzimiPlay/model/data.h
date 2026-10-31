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
struct VideoInfo
{
    QString videoId;        // 视频Id
    QString userId;         // 用户Id
    QString userAvatarId;   // 用户图像Id
    QString nickName;       // 用户昵称
    QString videoFileId;    // 视频文件Id
    QString photoFileId;    // 视频封面Id
    int64_t likeCount;      // 点赞量
    int64_t playCount;      // 播放量
    int64_t videoSize;      // 视频大小
    QString videoDesc;      // 视频描述信息
    QString videoTitle;     // 视频标题
    int64_t videoDuration;  // 持续时长(毫秒)
    QString videoUpTime;    // 视频上传时间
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



} //end model

#endif // DATA_H
