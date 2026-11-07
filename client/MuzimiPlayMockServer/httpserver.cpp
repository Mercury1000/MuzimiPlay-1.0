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

    //获取状态视频列表中：用户头像id，视频封面id与具体路径的映射关系
    //资源id从70000开始
    resourceId = 70000;
    for(int i = 0; i <200 ;i++)
    {
        idToPathMap.insert(QString::number(resourceId++),"/images/Avatar5.jpg");
        idToPathMap.insert(QString::number(resourceId++),"/images/videoCover5.png");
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
        roleTypeArray.append(2);
        userInfoObject["roleType"] = roleTypeArray;
        // 身份类型：0-未知，1-C端用户，2-B端用户
        // 临时用户的身份类型为空
        QJsonArray identityArray;
        identityArray.append(2);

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
        videoInfoObj["videoStatus"] = rand()%4+1;
        videoInfoObj["checkerId"] ="114514";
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

QHttpServerResponse HttpServer::statusVideoList(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[statusVideoList] 收到 statusVideoList 请求 , requestId =" << jsonReq["requestId"].toString();
    int pageCount = jsonReq["pageCount"].toInt();
    int videoStatus = jsonReq["videoStatus"].toInt();

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject ResultJsonBody;
    ResultJsonBody["totalCount"] = 200;

    QJsonArray videoList;
    int videoId = 70000,userId =70000,resourceId =70000;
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
        videoInfoObj["checkerId"] ="12345";
        videoInfoObj["checkerName"] ="李四";
        videoInfoObj["checkerAvatar"] ="50000";
        if(videoStatus)
            videoInfoObj["videoStatus"] = videoStatus;
        else
            videoInfoObj["videoStatus"] = rand()%4+1;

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

QHttpServerResponse HttpServer::checkVideo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[checkVideo] 收到 checkVideo 请求 , requestId = " << jsonReq["requestId"].toString();

    QString videoId = jsonReq["videoId"].toString();
    bool result = jsonReq["checkResult"].toBool();
    if(result) LOG()<< "视频" <<videoId<<"审核通过";
    else LOG()<< "视频" <<videoId<<"审核驳回";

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

QHttpServerResponse HttpServer::saleVideo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[saleVideo] 收到 saleVideo 请求 , requestId = " << jsonReq["requestId"].toString();

    QString videoId = jsonReq["videoId"].toString();
    LOG()<< "视频" <<videoId<<"上架";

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

QHttpServerResponse HttpServer::haltVideo(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[haltVideo] 收到 haltVideo 请求 , requestId = " << jsonReq["requestId"].toString();

    QString videoId = jsonReq["videoId"].toString();
    LOG()<< "视频" <<videoId<<"下架";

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

QHttpServerResponse HttpServer::getAdminByPhone(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[getAdminByPhone] 收到 getAdminByPhone 请求 , requestId = " << jsonReq["requestId"].toString();

    QString phoneNumber = jsonReq["phoneNumber"].toString();
    LOG() << "管理员手机号: " << phoneNumber;

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject userInfoJson;
    userInfoJson["userId"] = "1234";
    userInfoJson["nickname"] = "平台管理员";
    userInfoJson["roleType"] = 2;    //平台管理员
    userInfoJson["phoneNumber"] = phoneNumber;
    userInfoJson["userStatus"] = rand()%2 + 1;  //用户状态：1-启用 2-禁用
    userInfoJson["userMemo"] = "我是一个平台管理员";

    QJsonObject resultJson;
    resultJson["userInfo"] = userInfoJson;
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::getAdminListByStatus(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[getAdminListByStatus] 收到 getAdminListByStatus 请求 , requestId = " << jsonReq["requestId"].toString();

    int userStatus = jsonReq["userStatus"].toInt();
    if(0 == userStatus)
        LOG() << "获取所有管理员信息列表";
    else if(1 == userStatus)
        LOG() << "获取启用管理员信息列表";
    else
        LOG() << "获取禁用管理员信息列表";

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject resultJson;
    resultJson["totalCount"] = 200;

    //构造一页的管理员信息
    QJsonArray adminListJson;
    int pageCount = jsonReq["pageCount"].toInt();
    QStringList remarks = {"视频审核","运营人员2"};
    QStringList nickNames = {"管理员","李信"};
    int userId = 1234;
    long long phoneNumber = 15012345678;
    for(int i = 0; i < pageCount; ++i)
    {
        QJsonObject adminInfoJson;
        adminInfoJson["userId"] = QString::number(userId++);
        adminInfoJson["nickname"] = nickNames[rand()%2];
        adminInfoJson["roleType"] = 2;    //平台管理员
        adminInfoJson["phoneNumber"] = QString::number(phoneNumber++);
        if(0 == userStatus)
            adminInfoJson["userStatus"] = rand()%2 + 1;  //状态1-启用 2-禁用
        else
            adminInfoJson["userStatus"] = userStatus;
        adminInfoJson["userMemo"] = remarks[rand()%2];

        adminListJson.append(adminInfoJson);
    }
    resultJson["userList"] = adminListJson;
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::newAdministrator(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[newAdministrator] 收到 newAdministrator 请求 , requestId = " << jsonReq["requestId"].toString();

    QJsonObject adminJson = jsonReq["userInfo"].toObject();
    LOG() << "新增管理员信息:";
    LOG() << "nickname = "<< adminJson["nickname"].toString();
    int roleType = adminJson["roleType"].toInt();
    if(1 == roleType)
        LOG() <<"管理员角色： 超级管理员";
    else if(2 == roleType)
        LOG() <<"管理员角色： 普通管理员";

    LOG() << "userMemo = "<< adminJson["userMemo"].toString();
    LOG() << "phoneNumber = "<< adminJson["phoneNumber"].toString();

    int adminStatus = adminJson["userStatus"].toInt();
    if(1 == adminStatus)
        LOG() <<"管理员状态： 启用";
    else if(2 == adminStatus)
        LOG() <<"管理员状态： 禁用";

    //构造响应体
    QJsonObject jsonResp;
    jsonResp["requestId"] = jsonReq["requestId"].toString();
    jsonResp["errorCode"] = 0;
    jsonResp["errorMsg"] = "";

    QJsonObject resultJson;
    resultJson["userId"] = "23456";
    jsonResp["result"] = resultJson;

    //返回响应
    QJsonDocument docResp;
    docResp.setObject(jsonResp);

    QHttpServerResponse httpResp(docResp.toJson(),QHttpServerResponse::StatusCode::Ok);
    httpResp.setHeader("Content-Type","application/json;charset=utf8");
    return httpResp;
}

QHttpServerResponse HttpServer::setAdministrator(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setAdministrator] 收到 setAdministrator 请求 , requestId = " << jsonReq["requestId"].toString();

    QJsonObject adminJson = jsonReq["userInfo"].toObject();
    LOG() << "编辑管理员信息:";
    LOG() << "userId = " << adminJson["userId"].toString();
    LOG() << "nickname = " << adminJson["nickname"].toString();

    int adminStatus = adminJson["userStatus"].toInt();
    if(1 == adminStatus)
        LOG() << "管理员状态： 启用";
    else if(2 == adminStatus)
        LOG() << "管理员状态： 禁用";

    LOG() << "userMemo = " << adminJson["userMemo"].toString();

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

QHttpServerResponse HttpServer::setStatus(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[setStatus] 收到 setStatus 请求 , requestId = " << jsonReq["requestId"].toString();

    int adminStatus = jsonReq["userStatus"].toInt();
    QString userId = jsonReq["userId"].toString();
    LOG() << "userStatus = " << adminStatus;

    if(1 == adminStatus)
        LOG() << "修改管理员"<<userId<<"状态为： 启用";
    else if(2 == adminStatus)
        LOG() << "修改管理员"<<userId<<"状态为： 禁用";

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

QHttpServerResponse HttpServer::delAdministrator(const QHttpServerRequest &req)
{
    //解析请求数据
    QJsonDocument docReq = QJsonDocument::fromJson(req.body());
    const QJsonObject& jsonReq = docReq.object();
    LOG() << "[delAdministrator] 收到 delAdministrator 请求 , requestId = " << jsonReq["requestId"].toString();

    QString adminId = jsonReq["userId"].toString();
    LOG() << "管理员" << adminId << "删除成功";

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

