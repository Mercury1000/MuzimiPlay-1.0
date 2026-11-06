#include "httpserver.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <algorithm>
#include "util.h"

HttpServer *HttpServer::instance =nullptr;

HttpServer::HttpServer()
{}

HttpServer *HttpServer::getInstance()
{
    if( nullptr == instance)
    {
        instance = new HttpServer();
    }
    return instance;
}

bool HttpServer::init()
{
    bulidResponseData();
    //绑定路由规则
    httpServer.route("/hello",[=](const QHttpServerRequest& req){
        return hello(req);
    });
    httpServer.route("/HttpService/tempLogin",[=](const QHttpServerRequest& req){
        return tempLogin(req);
    });
    httpServer.route("/HttpService/allVideoList",[=](const QHttpServerRequest& req){
        return allVideoList(req);
    });
    httpServer.route("/HttpService/typeVideoList",[=](const QHttpServerRequest& req){
        return typeVideoList(req);
    });
    httpServer.route("/HttpService/tagVideoList",[=](const QHttpServerRequest& req){
        return tagVideoList(req);
    });
    httpServer.route("/HttpService/keyVideoList",[=](const QHttpServerRequest& req){
        return keyVideoList(req);
    });
    httpServer.route("/HttpService/downloadPhoto",[=](const QHttpServerRequest& req){
        return downloadPhoto(req);
    });
    httpServer.route("/HttpService/uploadPhoto",[=](const QHttpServerRequest& req){
        return uploadPhoto(req);
    });
    httpServer.route("/HttpService/downloadVideo",[=](const QHttpServerRequest& req){
        return downloadVideo(req);
    });
    httpServer.route("/HttpService/uploadVideo",[=](const QHttpServerRequest& req){
        return uploadVideo(req);
    });
    httpServer.route("/HttpService/getBarrage",[=](const QHttpServerRequest& req){
        return getBarrage(req);
    });
    httpServer.route("/HttpService/setPlay",[=](const QHttpServerRequest& req){
        return setPlay(req);
    });
    httpServer.route("/HttpService/setLike",[=](const QHttpServerRequest& req){
        return setLike(req);
    });
    httpServer.route("/HttpService/judgeLike",[=](const QHttpServerRequest& req){
        return judgeLike(req);
    });
    httpServer.route("/HttpService/newBarrage",[=](const QHttpServerRequest& req){
        return newBarrage(req);
    });
    httpServer.route("/HttpService/getUserInfo",[=](const QHttpServerRequest& req){
        return getUserInfo(req);
    });
    httpServer.route("/HttpService/setAvatar",[=](const QHttpServerRequest& req){
        return setAvatar(req);
    });
    httpServer.route("/HttpService/userVideoList",[=](const QHttpServerRequest& req){
        return userVideoList(req);
    });
    httpServer.route("/HttpService/removeVideo",[=](const QHttpServerRequest& req){
        return removeVideo(req);
    });
    httpServer.route("/HttpService/newAttention",[=](const QHttpServerRequest& req){
        return newAttention(req);
    });
    httpServer.route("/HttpService/delAttention",[=](const QHttpServerRequest& req){
        return delAttention(req);
    });
    httpServer.route("/HttpService/getCode",[=](const QHttpServerRequest& req){
        return getCode(req);
    });
    httpServer.route("/HttpService/vcodeLogin",[=](const QHttpServerRequest& req){
        return vcodeLogin(req);
    });
    httpServer.route("/HttpService/passwdLogin",[=](const QHttpServerRequest& req){
        return passwdLogin(req);
    });
    httpServer.route("/HttpService/sessionLogin",[=](const QHttpServerRequest& req){
        return sessionLogin(req);
    });
    httpServer.route("/HttpService/logout",[=](const QHttpServerRequest& req){
        return sessionLogin(req);
    });
    httpServer.route("/HttpService/setPassword",[=](const QHttpServerRequest& req){
        return setPassword(req);
    });
    httpServer.route("/HttpService/setNickname",[=](const QHttpServerRequest& req){
        return setNickname(req);
    });
    httpServer.route("/HttpService/newVideo",[=](const QHttpServerRequest& req){
        return newVideo(req);
    });
    //下载视频分片
    httpServer.route("/videos/",[=](const QString& filename){
        return downloadVideoSegment(filename);
    });
    int ret = httpServer.listen(QHostAddress::Any,8000);
    return 8000 == ret;
}

void HttpServer::bulidResponseData()
{
    //获取所有视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从10000开始
    int resourceId = 10000;
    for(int i = 0; i <100 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar1.jpg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover1.jpg");
        idToPathMap.insert(QString::number(resourceId++),"/videos/movie.m3u8");
    }
    //获取分类视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从20000开始
    resourceId = 20000;
    for(int i = 0; i <100 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar2.jpeg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover2.jpg");
        idToPathMap.insert(QString::number(resourceId++),"/videos/movie.m3u8");
    }
    //获取标签视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从30000开始
    resourceId = 30000;
    for(int i = 0; i <100 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar3.jpeg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover3.png");
        idToPathMap.insert(QString::number(resourceId++),"/videos/movie.m3u8");
    }

    //获取搜索视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从40000开始
    resourceId = 40000;
    for(int i = 0; i <100 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar4.jpeg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover4.png");
        idToPathMap.insert(QString::number(resourceId++),"/videos/movie.m3u8");
    }

    //获取用户视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从50000开始
    resourceId = 50000;
    for(int i = 0; i <100 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar5.jpg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover4.png");
        idToPathMap.insert(QString::number(resourceId++),"/videos/movie.m3u8");
    }

}

QHttpServerResponse HttpServer::hello(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[hello] 收到 hello 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject jsonBody;
    jsonBody["hello"] = "world";
    jsonResp["data"]=jsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::tempLogin(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[tempLogin] 收到 tempLogin 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject jsonBody;
    jsonBody["sessionId"] = QUuid::createUuid().toString().mid(25,12);
    jsonResp["result"]=jsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::allVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[allVideoList] 收到 allVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    int pageCount = jsonReq["pageCount"].toInt();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] = 100;

    QJsonArray videoList;
    int videoId = 10000,userId =10000,resourceId =10000;
    for(int i=0;i< pageCount;i++)
    {
        QJsonObject videoInfoObj;
        videoInfoObj["videoId"] = QString::number(videoId++);
        videoInfoObj["userId"] = QString::number(userId++);
        videoInfoObj["nickname"] = "用户昵称";
        videoInfoObj["userAvatarId"] = QString::number(resourceId++);
        videoInfoObj["photoFileId"] = QString::number(resourceId++);
        videoInfoObj["videoFileId"] = QString::number(resourceId++);
        videoInfoObj["likeCount"] =1234;
        videoInfoObj["playCount"] =1145;
        videoInfoObj["videoSize"] =10240;
        videoInfoObj["videoDesc"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoTitle"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoDuration"] =10000;
        videoInfoObj["videoUpTime"] ="2026-09-20 17:00:50";
        videoList.append(videoInfoObj);
    }
    ResultJsonBody["videoList"] = videoList;
    jsonResp["result"]= ResultJsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::typeVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[typeVideoList] 收到 typeVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    int pageCount = jsonReq["pageCount"].toInt();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    pageCount=10; // 作区分
    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] = 100;

    QJsonArray videoList;
    int videoId = 30000,userId =30000,resourceId =30000;
    for(int i=0;i< pageCount;i++)
    {
        QJsonObject videoInfoObj;
        videoInfoObj["videoId"] = QString::number(videoId++);
        videoInfoObj["userId"] = QString::number(userId++);
        videoInfoObj["nickname"] = "用户昵称";
        videoInfoObj["userAvatarId"] = QString::number(resourceId++);
        videoInfoObj["photoFileId"] = QString::number(resourceId++);
        videoInfoObj["videoFileId"] = QString::number(resourceId++);
        videoInfoObj["likeCount"] =1234;
        videoInfoObj["playCount"] =114514;
        videoInfoObj["videoSize"] =10240;
        videoInfoObj["videoDesc"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoTitle"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoDuration"] =10000;
        videoInfoObj["videoUpTime"] ="2026-09-20 17:00:50";
        videoList.append(videoInfoObj);
    }
    ResultJsonBody["videoList"] = videoList;
    jsonResp["result"]= ResultJsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::tagVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[tagVideoList] 收到 tagVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    int pageCount = jsonReq["pageCount"].toInt();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    pageCount=13;
    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] =26;

    QJsonArray videoList;
    int videoId = 20000,userId =20000,resourceId =20000;
    for(int i=0;i< pageCount;i++)
    {
        QJsonObject videoInfoObj;
        videoInfoObj["videoId"] = QString::number(videoId++);
        videoInfoObj["userId"] = QString::number(userId++);
        videoInfoObj["nickname"] = "用户昵称";
        videoInfoObj["userAvatarId"] = QString::number(resourceId++);
        videoInfoObj["photoFileId"] = QString::number(resourceId++);
        videoInfoObj["videoFileId"] = QString::number(resourceId++);
        videoInfoObj["likeCount"] =1234;
        videoInfoObj["playCount"] =114514;
        videoInfoObj["videoSize"] =10240;
        videoInfoObj["videoDesc"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoTitle"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoDuration"] =10000;
        videoInfoObj["videoUpTime"] ="2026-09-20 17:00:50";
        videoList.append(videoInfoObj);
    }
    ResultJsonBody["videoList"] = videoList;
    jsonResp["result"]= ResultJsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::keyVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[keyVideoList] 收到 keyVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    LOG() << jsonReq["searchKey"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    int pageCount = jsonReq["pageCount"].toInt();
    pageCount=12;
    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] = 24;

    QJsonArray videoList;
    int videoId = 40000,userId =40000,resourceId =40000;
    for(int i=0;i< pageCount;i++)
    {
        QJsonObject videoInfoObj;
        videoInfoObj["videoId"] = QString::number(videoId++);
        videoInfoObj["userId"] = QString::number(userId++);
        videoInfoObj["nickname"] = "用户昵称";
        videoInfoObj["userAvatarId"] = QString::number(resourceId++);
        videoInfoObj["photoFileId"] = QString::number(resourceId++);
        videoInfoObj["videoFileId"] = QString::number(resourceId++);
        videoInfoObj["likeCount"] =1234;
        videoInfoObj["playCount"] =114514;
        videoInfoObj["videoSize"] =10240;
        videoInfoObj["videoDesc"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoTitle"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoDuration"] =10000;
        videoInfoObj["videoUpTime"] ="2026-09-20 17:00:50";
        videoList.append(videoInfoObj);
    }
    ResultJsonBody["videoList"] = videoList;
    jsonResp["result"]= ResultJsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::downloadPhoto(const QHttpServerRequest &req)
{
    QUrlQuery query(req.url());
    QString requestId = query.queryItemValue("requestId");
    QString fileId = query.queryItemValue("fileId");
    LOG() << "[downloadPhoto] 收到 downloadPhoto 请求 , requestId =" <<requestId;

    //构造图片路径
    QDir dir(QDir::currentPath());
    dir.cdUp();dir.cdUp();
    QString imagePath = dir.absolutePath();
    imagePath += idToPathMap[fileId];
    //读取图片数据
    QByteArray imageData = loadFileToByteArray(imagePath);
    LOG() << fileId <<"--文件路径：" <<imagePath;
    //构造Http响应并返回
    QHttpServerResponse httpResp(imageData,QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/octet-stream");
    return httpResp;
}

QHttpServerResponse HttpServer::uploadPhoto(const QHttpServerRequest &req)
{
    QUrlQuery query(req.url());
    QString requestId = query.queryItemValue("requestId");
    QString sessionId = query.queryItemValue("sessionId");
    LOG() << "[uploadPhoto] 收到 uploadPhoto 请求 , requestId =" <<requestId;

    //读取图片数据
    QByteArray imageData =  req.body();

    //保存图片到服务器
    QDir dir(QDir::currentPath());
    dir.cdUp();dir.cdUp();
    QString imagePath = dir.absolutePath();
    imagePath += "/images/upload.jpg";
    writeByteArrayToFile(imagePath,imageData);
    idToPathMap["1000"] = "/images/upload.jpg";

    //构造响应体
    QJsonObject resultJson;
    resultJson["fileId"] = "1000";
    QJsonObject jsonResp;
    jsonResp["requestId"] = requestId;
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::downloadVideo(const QHttpServerRequest &req)
{
    QUrlQuery query(req.url());
    QString fileId = query.queryItemValue("fileId");
    LOG() << "[downloadVideo] 收到 downloadVideo 请求";

    //构造m3u8路径
    QDir dir(QDir::currentPath());
    dir.cdUp();dir.cdUp();
    QString m3u8Path = dir.absolutePath();
    m3u8Path += idToPathMap[fileId];
    LOG() << fileId <<"--文件路径：" <<m3u8Path;

    //读取图片数据
    QByteArray m3u8Data = loadFileToByteArray(m3u8Path);

    //构造Http响应并返回
    QHttpServerResponse httpResp(m3u8Data,QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/vnd.apple.mpegurl");
    return httpResp;
}

QHttpServerResponse HttpServer::uploadVideo(const QHttpServerRequest &req)
{
    QUrlQuery query(req.url());
    QString requestId = query.queryItemValue("requestId");
    QString sessionId = query.queryItemValue("sessionId");
    LOG() << "[uploadVideo] 收到 uploadVideo 请求 , requestId =" <<requestId;

    //读取视频数据
    QByteArray videoData =  req.body();
    //保存视频到服务器
    QDir dir(QDir::currentPath());
    dir.cdUp();dir.cdUp();
    QString videoPath = dir.absolutePath();
    videoPath += "/videos/upload.mp4";
    LOG() << videoPath;

    writeByteArrayToFile(videoPath,videoData);
    idToPathMap["60000"] = "/videos/upload.mp4";

    //构造响应体
    QJsonObject resultJson;
    resultJson["fileId"] = "60000";
    QJsonObject jsonResp;
    jsonResp["requestId"] = requestId;
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::downloadVideoSegment(const QString &filename)
{
    //构造视频分片路径
    QDir dir(QDir::currentPath());
    dir.cdUp();dir.cdUp();
    QString TsPath = dir.absolutePath();
    TsPath += "/videos/" +filename;

    //读取视频分片数据
    QByteArray TsData = loadFileToByteArray(TsPath);

    //构造Http响应并返回
    QHttpServerResponse httpResp(TsData,QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/octet-stream");
    return httpResp;
}

QHttpServerResponse HttpServer::getBarrage(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[getBarrage] 收到 getBarrage 请求 , requestId =" << jsonReq["requestId"].toString();
    QString videoId = jsonReq["videoId"].toString();
    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //构造一批弹幕数据
    //构造不同时间点的弹幕
    QList<BarrageInfo> barrageList;
    for(int i = 0; i < 3 ;i++)
    {
        int playTime = i + 2;
        BarrageInfo barrageInfo("10001",playTime,"我是弹幕"+QString::number(i));
        barrageList.append(barrageInfo);
    }
    //构造相同时间点的弹幕
    for(int i = 0; i < 5 ;i++)
    {
        int playTime = 3;
        BarrageInfo barrageInfo("10002",playTime,"我是第"+QString::number(playTime)+"秒的弹幕"+QString::number(i));
        barrageList.append(barrageInfo);
    }
    //按播放时间排序，客户端按相邻相同时间点分组
    std::sort(barrageList.begin(),barrageList.end(),
              [](const BarrageInfo& a,const BarrageInfo& b){ return a.playTime < b.playTime; });

    QJsonArray barrageArray;
    for(int i = 0; i < barrageList.size() ;i++)
    {
        QJsonObject barrageObj;
        barrageObj["barrageContent"] = barrageList[i].text;
        barrageObj["barrageTime"] =  barrageList[i].playTime;
        barrageObj["userId"] =  barrageList[i].userId;
        barrageObj["barrageId"] ="5000"+QString::number(i);
        barrageArray.append(barrageObj);
    }
    QJsonObject resultJson;
    resultJson["barrageList"] = barrageArray;
    resultJson["sessionId"] = QUuid::createUuid().toString().mid(25,12);

    jsonResp["result"]=resultJson;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::setPlay(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setPlay] 收到 setPlay 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::setLike(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setPlay] 收到 setLike 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::judgeLike(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setPlay] 收到 setPlay 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject resultJson;
    resultJson["isLike"] = false;
    jsonResp["result"]=resultJson;
    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::newBarrage(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[newBarrage] 收到 newBarrage 请求 , requestId =" << jsonReq["requestId"].toString();

    QString videoId = jsonReq["videoId"].toString();
    //解析出弹幕数据
    BarrageInfo barrageInfo;
    QJsonObject barrageJson = jsonReq["barrageInfo"].toObject();
    barrageInfo.text = barrageJson["barrageContent"].toString();
    barrageInfo.playTime = barrageJson["barrageTime"].toInteger();

    LOG() << "视频" <<videoId << "新增弹幕: " <<barrageInfo.playTime << "-" << barrageInfo.text;

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";


    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::getUserInfo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    const QString userId = jsonReq["userId"].toString();

    LOG() << "[getUserInfo] 收到 getUserInfo 请求 , requestId ="<< jsonReq["requestId"].toString()
          << ",userId ="<< userId;

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject userInfoObject;
    if(userId.isEmpty())
    {
        // 当前用户个人信息
        userInfoObject["userId"] = "1000001"; // 用户id
        userInfoObject["phoneNum"] = "15012345678"; // 手机号码
        userInfoObject["nickname"] = "张三"; // 用户昵称
        // 角色类型：0-未知，1-超级管理员，2-普通管理员，3-普通用户，4-临时用户
        QJsonArray roleTypeArray;
        roleTypeArray.append(3);
        userInfoObject["roleType"] = roleTypeArray;
        // 身份类型：0-未知，1-C端用户，2-B端用户
        // 临时用户的身份类型为空
        QJsonArray identityArray;
        identityArray.append(1);

        userInfoObject["identityType"] = identityArray;
        userInfoObject["likeCount"] = 12345; // 点赞数
        userInfoObject["playCount"] = 12346; // 播放数
        userInfoObject["followedCount"] = 123; // 关注数
        userInfoObject["followerCount"] = 123; // 粉丝数
        userInfoObject["userStatus"] = 0; // 用户状态 :0-无状态 1-启用 2-禁用 --主要是给管理员界面使用
        userInfoObject["isFollowing"] = 0; //  是否被关注
        userInfoObject["userMemo"] = ""; // 用户备注信息
        userInfoObject["userCTime"] = "2038-12-18 12:28:58"; // 用户创建时间
        userInfoObject["avatarFileId"] = "10003"; // 用户头像id
    }
    else
    {
        // 其他用户个人信息
        userInfoObject["userId"] = "1000002"; // 用户id
        userInfoObject["phoneNum"] = "15012345679"; // 手机号码
        userInfoObject["nickname"] = "李四"; // 用户昵称
        // 角色类型：0-未知，1-超级管理员，2-普通管理员，3-普通用户，4-临时用户
        QJsonArray roleTypeArray;
        roleTypeArray.append(3);
        userInfoObject["roleType"] = roleTypeArray;
        // 身份类型：0-未知，1-C端用户，2-B端用户
        // 临时用户的身份类型为空
        QJsonArray identityArray;
        identityArray.append(1);

        userInfoObject["identityType"] = identityArray;
        userInfoObject["likeCount"] = 23456; // 点赞数
        userInfoObject["playCount"] = 23456; // 播放数
        userInfoObject["followedCount"] = 1145; // 关注数
        userInfoObject["followerCount"] = 14; // 粉丝数
        userInfoObject["userStatus"] = 0; // 用户状态 :0-无状态 1-启用 2-禁用 --主要是给管理员界面使用
        userInfoObject["isFollowing"] = 0; // 是否被关注
        userInfoObject["userMemo"] = ""; // 用户备注信息
        userInfoObject["userCTime"] = "2038-12-18 12:28:58"; // 用户创建时间
        userInfoObject["avatarFileId"] = "20001"; // 用户头像id
    }
    QJsonObject resultJson;
    resultJson["userInfo"] = userInfoObject;
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::setAvatar(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setAvatar] 收到 setAvatar 请求 , requestId =" << jsonReq["requestId"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::userVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[userVideoList] 收到 userVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    int pageCount = jsonReq["pageCount"].toInt();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] = 100;

    QJsonArray videoList;
    int videoId = 50000,userId =20000,resourceId =50000;
    for(int i=0;i< pageCount;i++)
    {
        QJsonObject videoInfoObj;
        videoInfoObj["videoId"] = QString::number(videoId++);
        videoInfoObj["userId"] = QString::number(userId++);
        videoInfoObj["nickname"] = "用户昵称";
        videoInfoObj["userAvatarId"] = QString::number(resourceId++);
        videoInfoObj["photoFileId"] = QString::number(resourceId++);
        videoInfoObj["videoFileId"] = QString::number(resourceId++);
        videoInfoObj["likeCount"] =1234;
        videoInfoObj["playCount"] =1145;
        videoInfoObj["videoSize"] =10240;
        videoInfoObj["videoDesc"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoTitle"] ="【菲比啾比】菲比：这才是摇滚";
        videoInfoObj["videoDuration"] =10000;
        videoInfoObj["videoUpTime"] ="2026-09-20 17:00:50";
        videoInfoObj["videoStatus"] = 2;
        videoInfoObj["checkId"] ="114514";
        videoInfoObj["checkerName"] ="王五";
        videoInfoObj["checkerAvatar"] ="50000";
        videoList.append(videoInfoObj);
    }
    ResultJsonBody["videoList"] = videoList;
    jsonResp["result"]= ResultJsonBody;

    //返回响应
    QJsonDocument docResp ;
    docResp.setObject(jsonResp);
    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");

    return httpResp;
}

QHttpServerResponse HttpServer::removeVideo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[removeVideo] 收到 removeVideo 请求 , requestId = " << jsonReq["requestId"].toString()
          << ",videoId = " << jsonReq["videoId"].toString();
    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::newAttention(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[newAttention] 收到 newAttention 请求 , requestId = " << jsonReq["requestId"].toString()
          << ",userId = " << jsonReq["userId"].toString();
    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::delAttention(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[delAttention] 收到 delAttention 请求 , requestId = " << jsonReq["requestId"].toString()
          << ",userId = " << jsonReq["userId"].toString();
    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::getCode(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[getCode] 收到 getCode 请求 , requestId = " << jsonReq["requestId"].toString()
          << ",给phoneNumber" << jsonReq["phoneNumber"].toString() << "发送验证码123456";

    QJsonObject resultJson;
    resultJson["codeId"] = "111111";
    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";
    jsonResp["result"] = resultJson;
    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::vcodeLogin(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[vcodeLogin] 收到 vcodeLogin 请求 , requestId = " << jsonReq["requestId"].toString();
    QString phoneNumber=jsonReq["phoneNumber"].toString();
    QString verifyCode=jsonReq["verifyCode"].toString();
    QString codeId=jsonReq["codeId"].toString();

    LOG() << "phoneNumber=" << jsonReq["phoneNumber"].toString()
    << ", verifyCode=" << jsonReq["verifyCode"].toString()
    << ", codeId=" << jsonReq["codeId"].toString();

    int errorCode = 0;
    QString errorMsg;
    if(verifyCode!="123456")
    {
        errorCode = 601;
        errorMsg = "验证码错误";
    }
    if(codeId!="111111")
    {
        errorCode = 602;
        errorMsg = "验证码Id错误";
    }

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = errorCode;
    jsonResp["errorMsg"] = errorMsg;
    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::passwdLogin(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[passwdLogin] 收到 passwdLogin 请求 , requestId = " << jsonReq["requestId"].toString();
    QString phoneNumber=jsonReq["phoneNumber"].toString();
    QString password=jsonReq["password"].toString();


    LOG() << "phoneNumber=" << jsonReq["phoneNumber"].toString()
          << ", password=" << jsonReq["password"].toString();

    int errorCode = 0;
    QString errorMsg;
    if(phoneNumber!="18912345678")
    {
        errorCode = 603;
        errorMsg = "账号输入错误";
    }
    if(password!="zmjjkk66")
    {
        errorCode = 604;
        errorMsg = "密码输入错误";
    }

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = errorCode;
    jsonResp["errorMsg"] = errorMsg;
    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::sessionLogin(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[sessionLogin] 收到 sessionLogin 请求 , requestId = " << jsonReq["requestId"].toString()
          << ", sessionId =" << jsonReq["sessionId"].toString();


    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";
    QJsonObject resultJson;
    resultJson["isGuest"] = false;
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::logout(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[sessionLogin] 收到 sessionLogin 请求 , requestId = " << jsonReq["requestId"].toString()
          << ", sessionId =" << jsonReq["sessionId"].toString();


    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";
    QJsonObject resultJson;
    resultJson["sessionId"] = jsonReq["sessionId"].toString();
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::setPassword(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setPassword] 收到 setPassword 请求 , requestId = " << jsonReq["requestId"].toString()
          << ", password =" << jsonReq["password"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::setNickname(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setNickname] 收到 setNickname 请求 , requestId = " << jsonReq["requestId"].toString()
          << ", nickname =" << jsonReq["nickname"].toString();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::newVideo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[newVideo] 收到 newVideo 请求 , requestId = " << jsonReq["requestId"].toString();

    QJsonObject videoInfo = jsonReq["videoInfo"].toObject();
    QString videoFileId = videoInfo["videoFileId"].toString();
    QString photoFileId = videoInfo["photoFileId"].toString();
    QString videoTitle = videoInfo["videoTitle"].toString();
    int videoType = videoInfo["videoType"].toInteger();
    QString videoDesc = videoInfo["videoDesc"].toString();
    double duration = videoInfo["duration"].toDouble();
    LOG()<<"videoFileId : " << videoFileId;
    LOG()<<"photoFileId : " << photoFileId;
    LOG()<<"videoTitle : " << videoTitle;
    LOG()<<"videoDesc : " << videoDesc;
    LOG()<<"videoType : " << videoType;
    LOG()<<"duration : " << duration;

    QJsonArray tagArray = videoInfo["videoTag"].toArray();
    for(int i=0;i< tagArray.size();++i)
    {
        LOG() << "tagID" << i <<":" <<tagArray[i].toInt();
    }

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}



