#pragma once
#include <microservice_scaffold/rpc.h>
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/mail.h>
#include "svc_data.h"

namespace svc_user {

class UserServiceImpl : public ::api_message::UserService {
    public:
    UserServiceImpl(const SvcData::ptr &svc_data,
                    const ms_scaff::mq::Publisher::ptr &del_file_publisher,
                    const ms_scaff::mail::MailClient::ptr &mail_client);
    void tempLogin(::google::protobuf::RpcController *controller,
                   const ::api_message::TempLoginReq *request,
                   ::api_message::TempLoginRsp *response,
                   ::google::protobuf::Closure *done) override;
    void sessionLogin(::google::protobuf::RpcController *controller,
                      const ::api_message::SessionLoginReq *request,
                      ::api_message::SessionLoginRsp *response,
                      ::google::protobuf::Closure *done) override;
    void getCode(::google::protobuf::RpcController *controller,
                 const ::api_message::GetCodeReq *request,
                 ::api_message::GetCodeRsp *response,
                 ::google::protobuf::Closure *done) override;
    void vcodeLogin(::google::protobuf::RpcController *controller,
                    const ::api_message::CodeLoginReq *request,
                    ::api_message::CodeLoginRsp *response,
                    ::google::protobuf::Closure *done) override;
    void passwdLogin(::google::protobuf::RpcController *controller,
                     const ::api_message::PasswordLoginReq *request,
                     ::api_message::PasswordLoginRsp *response,
                     ::google::protobuf::Closure *done) override;
    void logout(::google::protobuf::RpcController *controller,
                const ::api_message::LogoutReq *request,
                ::api_message::LogoutRsp *response,
                ::google::protobuf::Closure *done) override;
    void setAvatar(::google::protobuf::RpcController *controller,
                   const ::api_message::SetAvatarReq *request,
                   ::api_message::SetAvatarRsp *response,
                   ::google::protobuf::Closure *done) override;
    void setNickname(::google::protobuf::RpcController *controller,
                     const ::api_message::SetNicknameReq *request,
                     ::api_message::SetNicknameRsp *response,
                     ::google::protobuf::Closure *done) override;
    void setPassword(::google::protobuf::RpcController *controller,
                     const ::api_message::SetPasswordReq *request,
                     ::api_message::SetPasswordRsp *response,
                     ::google::protobuf::Closure *done) override;
    void setStatus(::google::protobuf::RpcController *controller,
                   const ::api_message::SetUserStatusReq *request,
                   ::api_message::SetUserStatusRsp *response,
                   ::google::protobuf::Closure *done) override;
    void getUserInfo(::google::protobuf::RpcController *controller,
                     const ::api_message::GetUserInfoReq *request,
                     ::api_message::GetUserInfoRsp *response,
                     ::google::protobuf::Closure *done) override;
    void newAttention(::google::protobuf::RpcController *controller,
                      const ::api_message::NewFollowReq *request,
                      ::api_message::NewFollowRsp *response,
                      ::google::protobuf::Closure *done) override;
    void delAttention(::google::protobuf::RpcController *controller,
                      const ::api_message::DelFollowReq *request,
                      ::api_message::DelFollowRsp *response,
                      ::google::protobuf::Closure *done) override;
    void newAdministrator(::google::protobuf::RpcController *controller,
                          const ::api_message::NewAdminReq *request,
                          ::api_message::NewAdminRsp *response,
                          ::google::protobuf::Closure *done) override;
    void delAdministrator(::google::protobuf::RpcController *controller,
                          const ::api_message::DelAdminReq *request,
                          ::api_message::DelAdminRsp *response,
                          ::google::protobuf::Closure *done) override;
    void setAdministrator(::google::protobuf::RpcController *controller,
                          const ::api_message::SetAdminReq *request,
                          ::api_message::SetAdminRsp *response,
                          ::google::protobuf::Closure *done) override;
    void getAdminByEmail(::google::protobuf::RpcController *controller,
                         const ::api_message::GetAdminReq *request,
                         ::api_message::GetAdminRsp *response,
                         ::google::protobuf::Closure *done) override;
    void getAdminListByStatus(::google::protobuf::RpcController *controller,
                              const ::api_message::GetAdminListReq *request,
                              ::api_message::GetAdminListRsp *response,
                              ::google::protobuf::Closure *done) override;

    private:
    // 业务数据层的封装对象
    SvcData::ptr _svc_data;
    // 文件删除消息发布者对象
    ms_scaff::mq::Publisher::ptr _publisher;
    // 邮箱客户端发送邮箱验证码
    ms_scaff::mail::MailClient::ptr _mail_client;
};

} // namespace svc_user