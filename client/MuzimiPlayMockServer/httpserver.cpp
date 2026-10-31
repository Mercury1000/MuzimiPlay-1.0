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
    httpServer.route("/HttpService/downloadVideo",[=](const QHttpServerRequest& req){
        return downloadVideo(req);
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


