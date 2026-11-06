#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <QObject>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>

//角色类型
enum RoleType
{
    SuperAdmin = 1,
    Admin,
    User,
    TempUser
};

class BarrageInfo
{
public:
    QString userId;
    QString barrageId;
    int64_t playTime;
    QString text;

    BarrageInfo(const QString& userId = "",int64_t playTime = 0,const QString& text = "")
        : userId(userId)
        , playTime(playTime)
        , text(text)
    {}
};

class HttpServer : public QObject
{
    Q_OBJECT
public:
    static HttpServer* getInstance();
    bool init();
    void bulidResponseData();
private:
    HttpServer();
private:
    QHttpServerResponse hello(const QHttpServerRequest& req);
    QHttpServerResponse tempLogin(const QHttpServerRequest& req);
    QHttpServerResponse allVideoList(const QHttpServerRequest& req);
    QHttpServerResponse typeVideoList(const QHttpServerRequest& req);
    QHttpServerResponse tagVideoList(const QHttpServerRequest& req);
    QHttpServerResponse keyVideoList(const QHttpServerRequest& req);
    QHttpServerResponse downloadPhoto(const QHttpServerRequest& req);
    QHttpServerResponse uploadPhoto(const QHttpServerRequest& req);
    QHttpServerResponse downloadVideo(const QHttpServerRequest& req);
    QHttpServerResponse uploadVideo(const QHttpServerRequest& req);
    QHttpServerResponse downloadVideoSegment(const QString &filename);
    QHttpServerResponse getBarrage(const QHttpServerRequest& req);
    QHttpServerResponse setPlay(const QHttpServerRequest& req);
    QHttpServerResponse setLike(const QHttpServerRequest& req);
    QHttpServerResponse judgeLike(const QHttpServerRequest& req);
    QHttpServerResponse newBarrage(const QHttpServerRequest& req);
    QHttpServerResponse getUserInfo(const QHttpServerRequest& req);
    QHttpServerResponse setAvatar(const QHttpServerRequest& req);
    QHttpServerResponse userVideoList(const QHttpServerRequest& req);
    QHttpServerResponse removeVideo(const QHttpServerRequest& req);
    QHttpServerResponse newAttention(const QHttpServerRequest& req);
    QHttpServerResponse delAttention(const QHttpServerRequest& req);
    QHttpServerResponse getCode(const QHttpServerRequest& req);
    QHttpServerResponse vcodeLogin(const QHttpServerRequest& req);
    QHttpServerResponse passwdLogin(const QHttpServerRequest& req);
    QHttpServerResponse sessionLogin(const QHttpServerRequest& req);
    QHttpServerResponse logout(const QHttpServerRequest& req);
    QHttpServerResponse setPassword(const QHttpServerRequest& req);
    QHttpServerResponse setNickname(const QHttpServerRequest& req);
    QHttpServerResponse newVideo(const QHttpServerRequest& req);

private:
    static HttpServer* instance;
    QHttpServer httpServer;
    RoleType role = TempUser; //默认临时用户
    //存放资源id和路径的映射关系
    QMap<QString,QString> idToPathMap;
    //存放弹幕数据
    QList<BarrageInfo> barrageList;
};

#endif // HTTPSERVER_H
