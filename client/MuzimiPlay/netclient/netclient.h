#ifndef NETCLIENT_H
#define NETCLIENT_H

#include <QObject>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QNetworkAccessManager>
#include "../model/data.h"

namespace model {
class DataCenter;
}

namespace network
{
    class NetClient : public QObject
    {
        Q_OBJECT
    public:
        explicit NetClient(model::DataCenter* dataCenter);
        void hello();
        //临时用户登录
        void loginTempUser();
        //获取视频列表
        void getAllVideoList();
        //获取分类视频列表
        void getAllVideoListInKind(int kindId);
        //获取标签视频列表
        void getAllVideoListInTag(int tagId);
        //获取搜索视频列表
        void getAllVideoListSearchText(const QString& searchText);
        //下载图片
        void downloadPhoto(const QString& photoFileId);
        //下载视频(m3u8)
        void downloadVideo(const QString& videoFileId);
        //获取弹幕数据
        void getVideoBarrage(const QString &videoId);
        //更新视频播放量
        void setPlayNumber(const QString &videoId);
        //查询视频是否已点赞
        void getIsLikeVideo(const QString &videoId);
        //更新视频点赞数
        void setLikeNumber(const QString &videoId);
        //新增弹幕数据
        void uploadBarrage(const QString &videoId, const model::BarrageInfo &barrageInfo);

    private:
        QString makeRequestId();
        QNetworkReply* sendHttpRequest(const QString& resourcePath,QJsonObject& jsonBody);
        QJsonObject handleHttpResponse(QNetworkReply * httpReply, bool& ok, QString &errorMsg);
    private:
        QString HTTP_URL;
        QNetworkAccessManager httpClient;
        model::DataCenter* dataCenter = nullptr;
    };
}

#endif // NETCLIENT_H
