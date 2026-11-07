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
    bool init()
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
        httpServer.route("/HttpService/statusVideoList",[=](const QHttpServerRequest& req){
            return statusVideoList(req);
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
        httpServer.route("/HttpService/checkVideo",[=](const QHttpServerRequest& req){
            return checkVideo(req);
        });
        httpServer.route("/HttpService/saleVideo",[=](const QHttpServerRequest& req){
            return saleVideo(req);
        });
        httpServer.route("/HttpService/haltVideo",[=](const QHttpServerRequest& req){
            return haltVideo(req);
        });
        httpServer.route("/HttpService/getAdminByPhone",[=](const QHttpServerRequest& req){
            return getAdminByPhone(req);
        });
        httpServer.route("/HttpService/getAdminListByStatus",[=](const QHttpServerRequest& req){
            return getAdminListByStatus(req);
        });
        httpServer.route("/HttpService/newAdministrator",[=](const QHttpServerRequest& req){
            return newAdministrator(req);
        });
        httpServer.route("/HttpService/setAdministrator",[=](const QHttpServerRequest& req){
            return setAdministrator(req);
        });
        httpServer.route("/HttpService/setStatus",[=](const QHttpServerRequest& req){
            return setStatus(req);
        });
        httpServer.route("/HttpService/delAdministrator",[=](const QHttpServerRequest& req){
            return delAdministrator(req);
        });
        //下载视频分片
        httpServer.route("/videos/",[=](const QString& filename){
            return downloadVideoSegment(filename);
        });
        int ret = httpServer.listen(QHostAddress::Any,8000);
        return 8000 == ret;
    }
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
    QHttpServerResponse statusVideoList(const QHttpServerRequest& req);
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
    QHttpServerResponse checkVideo(const QHttpServerRequest& req);
    QHttpServerResponse saleVideo(const QHttpServerRequest& req);
    QHttpServerResponse haltVideo(const QHttpServerRequest& req);
    QHttpServerResponse getAdminByPhone(const QHttpServerRequest& req);
    QHttpServerResponse getAdminListByStatus(const QHttpServerRequest& req);
    QHttpServerResponse newAdministrator(const QHttpServerRequest& req);
    QHttpServerResponse setAdministrator(const QHttpServerRequest& req);
    QHttpServerResponse setStatus(const QHttpServerRequest& req);
    QHttpServerResponse delAdministrator(const QHttpServerRequest& req);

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
