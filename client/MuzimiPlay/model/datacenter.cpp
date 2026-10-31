#include "datacenter.h"
#include <QJsonArray>

namespace model
{
    DataCenter *DataCenter::instance = nullptr;
    DataCenter::~DataCenter()
    {
        delete kindAndTag;
        delete videoListPtr;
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

    VideoList *DataCenter::getVideoListPtr()
    {
        if(videoListPtr==nullptr)
            videoListPtr = new VideoList();
        return videoListPtr;
    }

    DataCenter::DataCenter(QObject *parent)
        : QObject{parent}
        , httpClient(this)
    {}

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
}
