#include "netclient.h"
#include <QJsonDocument>
#include <QStandardPaths>
#include <QJsonArray>
#include <QUrlQuery>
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

    const int seq = ++videoListRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/allVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                //筛选条件已切换：丢弃过期响应，避免串数据
                if(seq != videoListRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "获取所有视频列表请求出错: " << errorMsg;
                    emit dataCenter->getVideoListFailed();
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setVideoList(resultObj);
                videoList->setPageIndex(videoList->getPageIndex()+1);
                LOG() << "获取所有视频列表成功，requestId :" << replyObj["requestId"].toString();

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

    const int seq = ++videoListRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/typeVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(seq != videoListRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "获取分类视频列表请求出错: " << errorMsg;
                    emit dataCenter->getVideoListFailed();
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

    const int seq = ++videoListRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/tagVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(seq != videoListRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "获取标签视频列表请求出错: " << errorMsg;
                    emit dataCenter->getVideoListFailed();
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

    const int seq = ++videoListRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/keyVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(seq != videoListRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "获取搜索视频列表请求出错: " << errorMsg;
                    emit dataCenter->getVideoListFailed();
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

void NetClient::uploadVideo(const QString &videoPath)
{
    //1.构造请求
    // QString query = QString::asprintf("requestId=%s&sessionId=%s"
    //                                   ,makeRequestId().toStdString().c_str()
    //                                   ,dataCenter->getLoginSessionId().toStdString().c_str());
    QUrl url(HTTP_URL + "/HttpService/uploadVideo?");
    QUrlQuery query;
    query.addQueryItem("requestId",makeRequestId());
    query.addQueryItem("sessionId",dataCenter->getLoginSessionId());
    url.setQuery(query);

    QNetworkRequest httpReq(url);
    httpReq.setHeader(QNetworkRequest::ContentTypeHeader,"multipart/form-data");

    // 读取文件数据
    QByteArray videoData = loadFileToByteArray(videoPath);
    auto httpReply = httpClient.post(httpReq,videoData);

    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() <<"上传视频请求出错: " << errorMsg;
                    emit dataCenter->uploadVideoFailed();
                    return;
                }
                QJsonObject resultObj = replyObj["result"].toObject();
                QString fileId = resultObj["fileId"].toString();

                LOG() << "上传视频成功，requestId :" << replyObj["requestId"].toString() <<",fileId="<<fileId;
                emit dataCenter->uploadVideoDone(fileId);
            });
}

void NetClient::getVideoBarrage(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;
    barrageRequestVideoId = videoId;

    auto httpReply = sendHttpRequest("/HttpService/getBarrage",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                //又请求了其他视频的弹幕：这份响应已过期，不能动共享缓存
                if(videoId != barrageRequestVideoId)
                    return;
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

void NetClient::getUserInfo(const QString &userId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    if(!userId.isEmpty())
        reqBody["userId"] = userId;

    if(userId.isEmpty()) LOG() << "获取当前用户个人信息";
    else LOG() << "获取其他用户个人信息";

    auto httpReply = sendHttpRequest("/HttpService/getUserInfo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取用户信息请求出错: " << errorMsg;
                    return;
                }

                //将个人信息保存到dataCenter中
                LOG() << "获取用户信息成功，requestId :" << replyObj["requestId"].toString();
                QJsonObject resultObj = replyObj["result"].toObject();
                QJsonObject userInfoJson = resultObj["userInfo"].toObject();
                if(userId.isEmpty()){
                    dataCenter->setMyselfInfo(userInfoJson);
                    emit dataCenter->getMyselfInfoDone();
                }else{
                    dataCenter->setOtherUserInfo(userInfoJson);
                    emit dataCenter->getOtherUserInfoDone();
                }
            });
}

void NetClient::setAvatar(const QString &fileId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["fileId"] = fileId;

    auto httpReply = sendHttpRequest("/HttpService/setAvatar",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "setAvatar请求出错: " << errorMsg;
                    return;
                }

                LOG() << "setAvatar请求成功，requestId :" << replyObj["requestId"].toString();
                dataCenter->setAvatarId(fileId);
                emit dataCenter->setAvatarDone();
            });
}

void NetClient::getUserVideoList(const QString &userId, int pageIndex, model::VideoStatus videoStatus, const QString&whichPage)
{
    //兜底：没有会话、或要查的是自己的视频列表但当前未登录（临时用户）时不发请求。
    //服务端会话未登录会直接返回错误，界面已静默处理，这里从源头避免无效请求
    if(dataCenter->getLoginSessionId().isEmpty()
       || (userId.isEmpty() && !dataCenter->isLoggedIn()))
    {
        LOG() << "未登录，跳过获取用户视频列表请求";
        return;
    }

    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["pageIndex"] = pageIndex;
    //不传userId表示获取自己的视频列表：服务端用has_userid()判断，传空串会被当成"已指定用户"，
    //最终按空用户去查库，返回成功但没有任何视频
    if(!userId.isEmpty())
        reqBody["userId"] = userId;
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;
    reqBody["videoStatus"] = static_cast<int>(videoStatus);

    int checkSeq = 0;
    if("checkPage" == whichPage)
    {
        checkSeq = ++checkRequestSeq;
        LOG() << "获取审核页用户视频列表";
    }
    else if(userId.isEmpty()) LOG() << "获取当前用户视频列表";
    else LOG() << "获取其他用户视频列表";

    auto httpReply = sendHttpRequest("/HttpService/userVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取用户视频列表请求出错: " << errorMsg;
                    emit dataCenter->getUserVideoListFailed(whichPage);
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                if("myPage" == whichPage)
                {
                    dataCenter->setUserVideoList(resultObj);
                    auto userVideoList = dataCenter->getUserVideoListPtr();
                    userVideoList->setPageIndex(userVideoList->getPageIndex()+1);
                    if(userId.isEmpty())
                        LOG() << "获取当前用户视频列表成功，requestId :" << replyObj["requestId"].toString();
                    else
                        LOG() << "获取其他用户视频列表成功，requestId :" << replyObj["requestId"].toString();
                }
                else if("checkPage" == whichPage)
                {
                    //后面又发过审核页请求：这份响应已过期
                    if(checkSeq != checkRequestSeq)
                        return;
                    dataCenter->setCheckVideoList(resultObj);
                    auto checkVideoList = dataCenter->getCheckVideoListPtr();
                    checkVideoList->setPageIndex(checkVideoList->getPageIndex()+1);
                    LOG() << "获取审核页用户视频列表成功，requestId :" << replyObj["requestId"].toString();
                }
                emit dataCenter->getUserVideoListDone(userId,whichPage);
            });
}

void NetClient::getStatusVideoList(int videoStatus, int pageIndex)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["pageIndex"] = pageIndex;
    reqBody["videoStatus"] = videoStatus;
    reqBody["pageCount"] = model::VideoList::PAGE_COUNT;

    const int seq = ++checkRequestSeq;

    auto httpReply = sendHttpRequest("/HttpService/statusVideoList",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "获取状态视频列表请求出错: " << errorMsg;
                    emit dataCenter->getStatusVideoListFailed();
                    return;
                }
                //后面又发过审核页请求：这份响应已过期
                if(seq != checkRequestSeq)
                    return;
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                dataCenter->setCheckVideoList(resultObj);
                auto checkVideoList = dataCenter->getCheckVideoListPtr();
                checkVideoList->setPageIndex(checkVideoList->getPageIndex()+1);
                LOG() << "获取状态视频列表成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->getStatusVideoListDone();
            });
}

void NetClient::removeVideo(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/removeVideo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "removeVideo请求出错: " << errorMsg;
                    return;
                }
                LOG() << "removeVideo成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->removeVideoDone(videoId);
            });
}

void NetClient::newAttention(const QString &userId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["userId"] = userId;

    auto httpReply = sendHttpRequest("/HttpService/newAttention",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "newAttention 请求出错: " << errorMsg;
                    emit dataCenter->newAttentionFailed();
                    return;
                }
                LOG() << "newAttention 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->newAttentionDone();
            });
}

void NetClient::delAttention(const QString &userId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["userId"] = userId;

    auto httpReply = sendHttpRequest("/HttpService/delAttention",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "delAttention 请求出错: " << errorMsg;
                    emit dataCenter->delAttentionFailed();
                    return;
                }
                LOG() << "delAttention 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->delAttentionDone();
            });
}

void NetClient::getAuthCode(const QString &email)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["email"] = email;

    auto httpReply = sendHttpRequest("/HttpService/getCode",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "getAuthCode 请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                QJsonObject resultObj = replyObj["result"].toObject();
                QString authCodeId = resultObj["codeId"].toString();
                LOG() << "getAuthCode 成功，requestId :" << replyObj["requestId"].toString();

                emit dataCenter->getAuthCodeDone(authCodeId);
            });
}

void NetClient::loginWithEmail(const QString &email, const QString &authCode, const QString &authCodeId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["email"] = email;
    reqBody["verifyCode"] = authCode;
    reqBody["codeId"] = authCodeId;

    auto httpReply = sendHttpRequest("/HttpService/vcodeLogin",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "vcodeLogin 请求出错: " << errorMsg;
                    emit dataCenter->loginWithEmailDone(false,errorMsg);
                    return;
                }
                //d.解析响应正文数据
                LOG() << "vcodeLogin 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->loginWithEmailDone(true,"");
            });
}

void NetClient::loginWithPassword(const QString &userName, const QString &password)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["username"] = userName;
    reqBody["password"] = password;

    auto httpReply = sendHttpRequest("/HttpService/passwdLogin",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "passwdLogin 请求出错: " << errorMsg;
                    emit dataCenter->loginWithPasswordDone(false,errorMsg);
                    return;
                }
                //d.解析响应正文数据
                LOG() << "passwdLogin 成功，requestId :" << replyObj["requestId"].toString();
                QJsonObject resultObj = replyObj["result"].toObject();
                QString authCodeId = resultObj["codeId"].toString();
                emit dataCenter->loginWithPasswordDone(true,"");
            });
}

void NetClient::loginWithSessionId(const QString &sessionId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();

    auto httpReply = sendHttpRequest("/HttpService/sessionLogin",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                int errorCode = 0;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg,&errorCode);
                if(!ok)
                {
                    LOG() << "sessionLogin 请求出错: " << errorCode << errorMsg;
                    emit dataCenter->loginWithSessionIdDone(false,errorMsg,true,errorCode);
                    return;
                }
                //d.解析响应正文数据
                LOG() << "sessionLogin 成功，requestId :" << replyObj["requestId"].toString();
                QJsonObject resultObj = replyObj["result"].toObject();
                bool isTempUser = resultObj["isGuest"].toBool();
                emit dataCenter->loginWithSessionIdDone(true,"",isTempUser,0);
            });
}

void NetClient::logout()
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();

    auto httpReply = sendHttpRequest("/HttpService/logout",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "logout 请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                LOG() << "logout 成功，requestId :" << replyObj["requestId"].toString();
                QJsonObject resultObj = replyObj["result"].toObject();
                QString sessionId = resultObj["sessionId"].toString();
                dataCenter->setLoginSessionId(sessionId);
                emit dataCenter->logoutDone();
            });
}

void NetClient::setPassword(const QString &password)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["password"] = password;

    auto httpReply = sendHttpRequest("/HttpService/setPassword",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "setPassword 请求出错: " << errorMsg;
                    return;
                }
                //d.解析响应正文数据
                LOG() << "setPassword 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->setPasswordDone();
            });
}

void NetClient::setNickname(const QString &nickname)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["nickname"] = nickname;

    auto httpReply = sendHttpRequest("/HttpService/setNickname",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "setNickname 请求出错: " << errorMsg;
                    emit dataCenter->setNicknameFailed(errorMsg);
                    return;
                }
                //d.解析响应正文数据
                LOG() << "setNickname 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->setNicknameDone(nickname);
            });
}

void NetClient::uploadVideoDesc(const model::VideoDesc &videoDesc)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();

    QJsonObject videoInfoJson;
    videoInfoJson["videoFileId"] = videoDesc.videoFileId;
    videoInfoJson["photoFileId"] = videoDesc.photoFileId;
    videoInfoJson["videoTitle"] = videoDesc.videoTitle;
    videoInfoJson["videoDesc"] = videoDesc.videoDesc;
    videoInfoJson["duration"] = videoDesc.duration;

    auto kindAngTag = dataCenter->getKindAndTagPtr();
    if(!videoDesc.kind.isEmpty()){
        videoInfoJson["videoType"] = kindAngTag->getKindID(videoDesc.kind);
        QJsonArray tagsArray;
        for(auto& tag:videoDesc.tags)
        {
            tagsArray.append(kindAngTag->getTagID(videoDesc.kind,tag));
        }
        videoInfoJson["videoTag"] = tagsArray;
    }
    reqBody["videoInfo"] = videoInfoJson;

    auto httpReply = sendHttpRequest("/HttpService/newVideo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "newVideo 请求出错: " << errorMsg;
                    emit dataCenter->uploadVideoDescFailed();
                    return;
                }
                //d.解析响应正文数据
                LOG() << "newVideo 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->uploadVideoDescDone();
            });
}

void NetClient::checkVideo(const QString &videoId, bool result)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;
    reqBody["checkResult"] = result;

    auto httpReply = sendHttpRequest("/HttpService/checkVideo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "checkVideo 请求出错: " << errorMsg;
                    emit dataCenter->checkVideoFailed();
                    return;
                }
                //d.解析响应正文数据
                LOG() << "checkVideo 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->checkVideoDone();
            });
}

void NetClient::putupVideo(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/saleVideo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "saleVideo 请求出错: " << errorMsg;
                    emit dataCenter->putupVideoFailed();
                    return;
                }
                //d.解析响应正文数据
                LOG() << "saleVideo 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->putupVideoDone();
            });
}

void NetClient::putdownVideo(const QString &videoId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["videoId"] = videoId;

    auto httpReply = sendHttpRequest("/HttpService/haltVideo",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "haltVideo 请求出错: " << errorMsg;
                    emit dataCenter->putdownVideoFailed();
                    return;
                }
                //d.解析响应正文数据
                LOG() << "haltVideo 成功，requestId :" << replyObj["requestId"].toString();
                emit dataCenter->putdownVideoDone();
            });
}

void NetClient::getAdminInfoByEmail(const QString &email)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["email"] = email;

    const int seq = ++adminRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/getAdminByEmail",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(seq != adminRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "getAdminByEmail 请求出错: " << errorMsg;
                    emit dataCenter->getAdminInfoByEmailFailed();
                    return;
                }
                //解析管理员信息
                dataCenter->setAdminList(replyObj["result"].toObject(),false);

                //发送信号通知界面更新
                emit dataCenter->getAdminInfoByEmailDone();
                LOG() << "getAdminByEmail 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::getAdminListByStatus(int pageIndex, model::UserStatus userStatus)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["pageIndex"] = pageIndex;
    reqBody["pageCount"] = model::AdminList::PAGE_COUNT;
    reqBody["userStatus"] = static_cast<int>(userStatus);

    const int seq = ++adminRequestSeq;
    auto httpReply = sendHttpRequest("/HttpService/getAdminListByStatus",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(seq != adminRequestSeq)
                    return;
                if(!ok)
                {
                    LOG() << "getAdminListByStatus 请求出错: " << errorMsg;
                    emit dataCenter->getAdminListByStatusFailed();
                    return;
                }
                //解析管理员列表
                dataCenter->setAdminList(replyObj["result"].toObject(),true);

                //发送信号通知界面更新
                emit dataCenter->getAdminListByStatusDone();
                LOG() << "getAdminListByStatus 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::newAdmin(const model::AdminInfo &adminInfo)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();

    QJsonObject userInfoJson;
    userInfoJson["nickname"] = adminInfo.nickName;
    userInfoJson["roleType"] = adminInfo.roleType;
    userInfoJson["userStatus"] = adminInfo.userStatus;
    userInfoJson["userMemo"] = adminInfo.remark;
    userInfoJson["email"] = adminInfo.email;
    reqBody["userInfo"] =userInfoJson;

    auto httpReply = sendHttpRequest("/HttpService/newAdministrator",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "newAdministrator 请求出错: " << errorMsg;
                    return;
                }

                LOG() << "新增管理员的id=" <<replyObj["result"].toObject()["userId"].toString();
                //发送信号通知界面更新
                emit dataCenter->newAdminDone();
                LOG() << "newAdministrator 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::editAdmin(const model::AdminInfo &adminInfo)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();

    QJsonObject userInfoJson;
    userInfoJson["userId"] = adminInfo.userId;
    userInfoJson["nickname"] = adminInfo.nickName;
    userInfoJson["userStatus"] = static_cast<int>(adminInfo.userStatus);
    userInfoJson["userMemo"] = adminInfo.remark;
    reqBody["userInfo"] = userInfoJson;

    auto httpReply = sendHttpRequest("/HttpService/setAdministrator",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "setAdministrator 请求出错: " << errorMsg;
                    return;
                }
                //发送信号通知界面更新
                emit dataCenter->editAdminDone();
                LOG() << "setAdministrator 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::setAdminStatus(const model::AdminInfo &adminInfo)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["userId"] = adminInfo.userId;
    reqBody["userStatus"] = static_cast<int>(adminInfo.userStatus);

    auto httpReply = sendHttpRequest("/HttpService/setStatus",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "setAdminStatus 请求出错: " << errorMsg;
                    emit dataCenter->setAdminStatusFailed();
                    return;
                }
                //发送信号通知界面更新
                emit dataCenter->setAdminStatusDone();
                LOG() << "setAdminStatus 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::delAdmin(const QString &adminId)
{
    //构造请求体
    QJsonObject reqBody;
    reqBody["sessionId"] = dataCenter->getLoginSessionId();
    reqBody["userId"] = adminId;

    auto httpReply = sendHttpRequest("/HttpService/delAdministrator",reqBody);
    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() << "delAdministrator 请求出错: " << errorMsg;
                    return;
                }
                //发送信号通知界面更新
                emit dataCenter->delAdminDone();
                LOG() << "delAdministrator 成功，requestId :" << replyObj["requestId"].toString();
            });
}

void NetClient::uploadPhoto(const QByteArray &imageData,QWidget* who)
{
    //1.构造请求
    QString query = QString::asprintf("requestId=%s&sessionId=%s"
                                      ,makeRequestId().toStdString().c_str()
                                      ,dataCenter->getLoginSessionId().toStdString().c_str());

    QNetworkRequest httpReq;
    httpReq.setUrl(HTTP_URL+"/HttpService/uploadPhoto?"+query);
    httpReq.setHeader(QNetworkRequest::ContentTypeHeader,"application/octet-stream");
    auto httpReply = httpClient.post(httpReq,imageData);

    connect(httpReply,&QNetworkReply::finished,this,[=]()
            {
                bool ok =false;
                QString errorMsg;
                QJsonObject replyObj = handleHttpResponse(httpReply,ok,errorMsg);
                if(!ok)
                {
                    LOG() <<"上传图片请求出错: " << errorMsg;
                    emit dataCenter->uploadPhotoFailed(who);
                    return;
                }
                QJsonObject resultObj = replyObj["result"].toObject();
                QString fileId = resultObj["fileId"].toString();

                LOG() << "上传图片成功，requestId :" << replyObj["requestId"].toString() <<",fileId="<<fileId;
                emit dataCenter->uploadPhotoDone(fileId,who);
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

QJsonObject NetClient::handleHttpResponse(QNetworkReply * httpReply, bool& ok, QString &errorMsg, int* errorCode)
{
    //http层出错和响应解析失败时，errorCode保持0，表示没有拿到服务端错误码
    if(errorCode)
        *errorCode = 0;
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
        if(errorCode)
            *errorCode = replyObj["errorCode"].toInt();
        httpReply->deleteLater();
        return QJsonObject();
    }
    ok = true;
    httpReply->deleteLater();
    return replyObj;
}

} //end network
