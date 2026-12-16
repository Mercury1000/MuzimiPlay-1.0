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
    //与服务端 vp_error::VpError::SESSION_INVALID 对应：会话不存在
    constexpr int SESSION_INVALID = 11;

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
        //上传图片
        void uploadPhoto(const QByteArray& imageData,QWidget* who);
        //下载视频(m3u8)
        void downloadVideo(const QString& videoFileId);
        //上传视频
        void uploadVideo(const QString &videoPath);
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
        //获取用户信息
        void getUserInfo(const QString& userId);
        //设置用户头像
        void setAvatar(const QString &fileId);
        //获取用户视频列表
        void getUserVideoList(const QString &userId, int pageIndex, model::VideoStatus videoStatus, const QString&whichPage);
        //获取指定状态视频列表
        void getStatusVideoList(int videoStatus,int pageIndex);
        //删除视频
        void removeVideo(const QString &videoId);
        //关注用户
        void newAttention(const QString& userId);
        //取关用户
        void delAttention(const QString& userId);
        //获取验证码
        void getAuthCode(const QString& email);
        //邮箱登录
        void loginWithEmail(const QString &email, const QString &authCode, const QString &authCodeId);
        //密码登录
        void loginWithPassword(const QString &userName, const QString &password);
        //session登录
        void loginWithSessionId(const QString &sessionId);
        //退出登录
        void logout();
        //修改密码
        void setPassword(const QString &password);
        //修改昵称
        void setNickname(const QString& nickname);
        //上传新增视频信息
        void uploadVideoDesc(const model::VideoDesc &videoDesc);
        //审核视频
        void checkVideo(const QString& videoId,bool result);
        //上架视频
        void putupVideo(const QString& videoId);
        //下架视频
        void putdownVideo(const QString& videoId);
        //获取管理员信息-通过邮箱
        void getAdminInfoByEmail(const QString& email);
        //获取管理员列表-通过状态
        void getAdminListByStatus(int pageIndex,model::UserStatus userStatus);
        //新增管理员
        void newAdmin(const model::AdminInfo& adminInfo);
        //编辑管理员
        void editAdmin(const model::AdminInfo& adminInfo);
        //设置管理员状态
        void setAdminStatus(const model::AdminInfo& adminInfo);
        //删除管理员
        void delAdmin(const QString& adminId);
    private:
        QString makeRequestId();
        //发送Post请求
        QNetworkReply* sendHttpRequest(const QString& resourcePath,QJsonObject& jsonBody);
        QJsonObject handleHttpResponse(QNetworkReply * httpReply, bool& ok, QString &errorMsg, int* errorCode = nullptr);
    private:
        QString HTTP_URL;
        QNetworkAccessManager httpClient;
        model::DataCenter* dataCenter = nullptr;
        //审核页请求序号：并发请求只接受最新一次的响应
        int checkRequestSeq = 0;
        //弹幕请求归属：只接受最新一次请求的响应，防止旧视频响应污染当前缓存
        QString barrageRequestVideoId;
        //管理员列表请求序号：邮箱/状态/翻页并发时只接受最新一次
        int adminRequestSeq = 0;
        //首页视频列表请求序号：切换筛选条件后丢弃旧响应
        int videoListRequestSeq = 0;
    };
}

#endif // NETCLIENT_H
