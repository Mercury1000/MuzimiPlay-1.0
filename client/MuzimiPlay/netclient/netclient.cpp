#include "netclient.h"
#include <QJsonDocument>
#include <QStandardPaths>
#include <QJsonArray>
#include "util.h"
#include "../model/datacenter.h"

namespace network
{
NetClient::NetClient(model::DataCenter *dataCenter)
    : dataCenter(dataCenter)
{
    HTTP_URL = dataCenter->getServerUrl();
}

void NetClient::hello()
{
    QJsonObject reqBody;
    auto httpReply = sendHttpRequest("/hello",reqBody);

    //3.异步处理请求
    connect(httpReply,&QNetworkReply::finished,this,[=]()
    {
        bool ok =false;
        QString errorMsg;
        QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
        if(!ok)
        {
            LOG() << "http请求出错: " << errorMsg;
            return;
        }
        //d.解析响应正文数据
        QJsonObject resultObj = replyObj["data"].toObject();
        LOG() << resultObj["hello"].toString();

        //e.保存到dataCenter

        //f.通知界面进行数据展示(根据请求确定是否需要)
        emit dataCenter->HelloDone();
    });
}

void NetClient::loginTempUser()
{
    QJsonObject reqBody;
    auto httpReply = sendHttpRequest("/HttpService/tempLogin",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "临时用户登录请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setLoginSessionId(resultObj["sessionId"].toString());
                LOG() << "临时用户登录成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->loginTempUserDone();
            });
}

void NetClient::getAllVideoList()
{
    //构造请求体
    auto videoList = dataCenter->getVideoListPtr();
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["pageIndex"] = videoList->getPageIndex();
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;

    auto httpReply = sendHttpRequest("/HttpService/allVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取视频列表请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setVideoList(resultObj);
                videoList->setPageIndex(videoList->getPageIndex()+1);
                LOG() << "获取视频列表成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getAllVideoListDone();
            });
}

void NetClient::getAllVideoListInKind(int kindId)
{
    //构造请求体
    auto videoList = dataCenter->getVideoListPtr();
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoTypeId"] = kindId;
    reqBody["pageIndex"] = videoList->getPageIndex();
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;

    auto httpReply = sendHttpRequest("/HttpService/typeVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取分类视频列表请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setVideoList(resultObj);
                videoList->setPageIndex(videoList->getPageIndex()+1);
                LOG() << "获取分类视频列表成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getAllVideoListInKindDone();
            });
}

void NetClient::getAllVideoListInTag(int tagId)
{
    //构造请求体
    auto videoList = dataCenter->getVideoListPtr();
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoTypeId"] = tagId;
    reqBody["pageIndex"] = videoList->getPageIndex();
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;

    auto httpReply = sendHttpRequest("/HttpService/tagVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取标签视频列表请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setVideoList(resultObj);
                videoList->setPageIndex(videoList->getPageIndex()+1);
                LOG() << "获取标签视频列表成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getAllVideoListInTagDone();
            });
}

void NetClient::getAllVideoListSearchText(const QString &searchText)
{
    //构造请求体
    auto videoList = dataCenter->getVideoListPtr();
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["searchKey"] = searchText;
    reqBody["pageIndex"] = videoList->getPageIndex();
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;

    auto httpReply = sendHttpRequest("/HttpService/keyVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取搜索视频列表请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setVideoList(resultObj);
                videoList->setPageIndex(videoList->getPageIndex()+1);
                LOG() << "获取搜索视频列表成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getAllVideoListSearchTextDone();
            });
}

//GET请求
void NetClient::downloadPhoto(const QString &photoFileId)
{
    //1.构造请求
    QString query = QString::asprintf("requestId=%s&sessionId=%s&fileId=%s"
                              ,makeRequestId().toStdString().c_str()
                              ,dataCenter->getLoginSessionId().toStdString().c_str()
                              ,photoFileId.toStdString().c_str());
    //2.发送请求
    QNetworkRequest httpReq;
    httpReq.setUrl(QUrl(HTTP_URL+ "/HttpService/downloadPhoto?"+query));
    QNetworkReply* httpReply = httpClient.get(httpReq);
    //3.处理应答
    connect(httpReply,&QNetworkReply::finished,this,[=]()
    {
        if(httpReply->error()!=QNetworkReply::NoError)
        {
            LOG()<<" 下载图片失败: "<< httpReply->errorString();
            httpReply->deleteLater();
            return;
        }

        QByteArray imageData = httpReply->readAll();
        emit dataCenter->downloadPhotoDone(photoFileId,imageData);
        httpReply->deleteLater();
        LOG() << "下载图片成功, 图片id："<< photoFileId;
    });
}

void NetClient::downloadVideo(const QString &videoFileId)
{
    //1.构造请求
    QString query = "fileId="+videoFileId;
    //2.发送请求
    QNetworkRequest httpReq;
    httpReq.setUrl(QUrl(HTTP_URL+ "/HttpService/downloadVideo?"+query));
    QNetworkReply* httpReply = httpClient.get(httpReq);
    //3.处理应答
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                if(httpReply->error()!=QNetworkReply::NoError)
                {
                    LOG()<<" 下载视频失败: "<< httpReply->errorString();
                    httpReply->deleteLater();
                    return;
                }

                QByteArray m3u8Data = httpReply->readAll();
                QString m3u8FilePath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
                m3u8FilePath+="/";
                m3u8FilePath+=videoFileId;
                m3u8FilePath+=".m3u8";
                LOG() << m3u8FilePath;
                writeByteArrayToFile(m3u8FilePath,m3u8Data);

                emit dataCenter->downloadVideoDone(videoFileId,m3u8FilePath);
                httpReply->deleteLater();
                LOG() << "下载视频成功, 视频文件id："<< videoFileId;
            });
}

void NetClient::getVideoBarrage(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/getBarrage",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取视频弹幕数据请求出错: " << errorMsg;
                    //请求失败也别把上一个视频的弹幕带过去
                    dataCenter->setBarrageData(QJsonArray());
                    emit dataCenter->getVideoBarrageDone(videoId,false);
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setBarrageData(resultObj["barrageList"].toArray());
                LOG() << "获取视频弹幕数据成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getVideoBarrageDone(videoId,true);
            });
}

void NetClient::setPlayNumber(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/setPlay",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "更新播放量请求出错: " << errorMsg;
                    return;
                }
                LOG() << "更新播放量成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::getIsLikeVideo(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/judgeLike",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "judgeLike请求出错: " << errorMsg;
                    return;
                }
                LOG() << "judgeLike请求成功，requestId :" << replyObj["requestId"].toString();
                QJsonObject resultObj = replyObj["result"].toObject();
                emit dataCenter->getIsLikeVideoDone(videoId,resultObj["isLike"].toBool());
            });

}

void NetClient::setLikeNumber(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/setLike",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "更新点赞量请求出错: " << errorMsg;
                    return;
                }
                LOG() << "更新点赞量成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::uploadBarrage(const QString &videoId, const model::BarrageInfo &barrageInfo)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    //构造弹幕信息
    QJsonObject barrageJson;
    barrageJson["barrageContent"] = barrageInfo.text;
    barrageJson["barrageTime"] = barrageInfo.playTime;
    reqBody["barrageInfo"] = barrageJson;

    auto httpReply = sendHttpRequest("/HttpService/newBarrage",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "新增弹幕请求出错: " << errorMsg;
                    return;
                }
                LOG() << "新增弹幕成功，requestId :" << replyObj["requestId"].toString();
            });
}

QString NetClient::makeRequestId()
{
    return "R" + QUuid::createUuid().toString().sliced(25,12);
}

QNetworkReply *NetClient::sendHttpRequest(const QString &resourcePath, QJsonObject &jsonBody)
{
    //1.构建请求
    QNetworkRequest httpReq;
    //请求头
    httpReq.setUrl(HTTP_URL+resourcePath);
    httpReq.setHeader(QNetworkRequest::ContentTypeHeader,"application/json;charset=utf8");
    //请求体
    jsonBody["requestId"] = makeRequestId();
    QJsonDocument doc(jsonBody);
    //2.发送请求
    return httpClient.post(httpReq,doc.toJson());
}

QJsonObject NetClient::handleHttpResponse(QNetworkReply * httpReply, bool& ok, QString &errorMsg)
{
    //a.判定http层是否出错
    if(httpReply->error()!=QNetworkReply::NoError)
    {
        ok = false;
        errorMsg = httpReply->errorString();
        httpReply->deleteLater();
        return QJsonObject();
    }
    //b.反序列化
    QByteArray replyBody = httpReply->readAll();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(replyBody);
    if(jsonDoc.isNull())
    {
        ok = false;
        errorMsg ="解析JSON文件失败";
        httpReply->deleteLater();
        return QJsonObject();
    }
    //c. 判断业务逻辑是否出错
    QJsonObject replyObj = jsonDoc.object();
    if(replyObj["errorCode"].toInt()!=0)
    {
        ok = false;
        errorMsg = replyObj["errorMsg"].toString();
        httpReply->deleteLater();
        return QJsonObject();
    }
    ok = true;
    httpReply->deleteLater();
    return replyObj;
}

} //end network
