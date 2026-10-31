#ifndef DATACENTER_H
#define DATACENTER_H

#include <QObject>
#include "data.h"
#include "../netclient/netclient.h"

namespace model {
class DataCenter : public QObject
{
    Q_OBJECT

public:
    ~DataCenter();
    const QString& getServerUrl() const;
    static DataCenter* getInstance();
    const KindAndTag* getKindAndTagPtr();
    VideoList* getVideoListPtr();
    const QString & getLoginSessionId() const;
    QMap<int64_t,QList<BarrageInfo>> &getBarrageData();

    void setLoginSessionId(const QString &sessionId);
    void setVideoList(const QJsonObject &videoListJsonObj);
    void setBarrageData(const QJsonArray &barrageArray);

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

public:
    //定义所有异步请求方法
    void helloAsync();
    void loginTempUserAsync();
    void getAllVideoListAsync();
    void getAllVideoListInKindAsync(int kindId);
    void getAllVideoListInTagAsync(int tagId);
    void getAllVideoListSearchTextAsync(const QString& searchText);
    void downloadPhotoAsync(const QString& photoFileId);
    void downloadVideoAsync(const QString& videoFileId);
    void getVideoBarrageAsync(const QString& videoId);
    void setPlayNumberAsync(const QString& videoId);
    void setLikeNumberAsync(const QString& videoId);
    void getIsLikeVideoAsync(const QString& videoId);
    void uploadBarrageAsync(const QString& videoId,const BarrageInfo& barrageInfo);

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
};

} //model end
#endif // DATACENTER_H
