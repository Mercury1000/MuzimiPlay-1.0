#include "svc_rpc.h"
#include <common/error.h>

namespace svc_user {

UserServiceImpl::UserServiceImpl(const SvcData::ptr &svc_data,
                                 const ms_scaff::mq::Publisher::ptr &publisher,
                                 const ms_scaff::mail::MailClient::ptr &mail_client)
    : _svc_data(svc_data), _publisher(publisher), _mail_client(mail_client) {}

void UserServiceImpl::tempLogin(::google::protobuf::RpcController *controller,
                                const ::api_message::TempLoginReq *request,
                                ::api_message::TempLoginRsp *response,
                                ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    try {
        auto ssid = _svc_data->tempLogin();
        auto result = response->mutable_result();
        result->set_sessionid(ssid);
    } catch (vp_error::VpException &e) {
        ERR("临时登录处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("临时登录处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("临时登录处理成功：{}", request_id);
}
void UserServiceImpl::sessionLogin(::google::protobuf::RpcController *controller,
                                   const ::api_message::SessionLoginReq *request,
                                   ::api_message::SessionLoginRsp *response,
                                   ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    try {
        bool ret = _svc_data->SessionLogin(session_id);
        auto result = response->mutable_result();
        result->set_isguest(ret);

    } catch (vp_error::VpException &e) {
        ERR("会话登录处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("会话登录处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("会话登录处理成功：{}", request_id);
}
void UserServiceImpl::getCode(::google::protobuf::RpcController *controller,
                              const ::api_message::GetCodeReq *request,
                              ::api_message::GetCodeRsp *response,
                              ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &email = request->email();
    try {
        // 生成验证码ID和验证码,添加到缓存
        std::string code, code_id;
        _svc_data->getVerifyCode(session_id, code_id, code);
        // 通过邮箱客户端向用户发送验证码
        bool ok = _mail_client->send(email, code);
        if (!ok) {
            throw vp_error::VpException(vp_error::VpError::MAIL_CODE_ERROR);
        }
        // 组织响应
        auto result = response->mutable_result();
        result->set_codeid(code_id);

    } catch (vp_error::VpException &e) {
        ERR("获取验证码处理失败：{}-{}-{}", email, request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取验证码处理失败：{}-{}-{}", email, request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取验证码处理成功：{}", request_id);
}
void UserServiceImpl::vcodeLogin(::google::protobuf::RpcController *controller,
                                 const ::api_message::CodeLoginReq *request,
                                 ::api_message::CodeLoginRsp *response,
                                 ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &email = request->email();
    const std::string &code_id = request->codeid();
    const std::string &vcode = request->verifycode();

    try {
        // 校验验证码
        _svc_data->loginOrRegister(session_id, code_id, vcode, email);

    } catch (vp_error::VpException &e) {
        ERR("验证码登录处理失败：{}-{}-{}", email, request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("验证码登录处理失败：{}-{}-{}", email, request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("验证码登录处理成功：{}", request_id);
}
void UserServiceImpl::passwdLogin(::google::protobuf::RpcController *controller,
                                  const ::api_message::PasswordLoginReq *request,
                                  ::api_message::PasswordLoginRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &username = request->username();
    const std::string &password = request->password();
    try {
        // 校验密码
        _svc_data->passwordLogin(session_id, username, password);
    } catch (vp_error::VpException &e) {
        ERR("密码登录处理失败：{}-{}-{}", username, request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("密码登录处理失败：{}-{}-{}", username, request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("密码登录处理成功：{}", request_id);
}
void UserServiceImpl::logout(::google::protobuf::RpcController *controller,
                             const ::api_message::LogoutReq *request,
                             ::api_message::LogoutRsp *response,
                             ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();

    try {
        auto new_session_id = _svc_data->logout(session_id);
        auto result = response->mutable_result();
        result->set_sessionid(new_session_id);
    } catch (vp_error::VpException &e) {
        ERR("退出登录处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("退出登录处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("退出登录处理成功：{}", request_id);
}
void UserServiceImpl::setAvatar(::google::protobuf::RpcController *controller,
                                const ::api_message::SetAvatarReq *request,
                                ::api_message::SetAvatarRsp *response,
                                ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &file_id = request->fileid();
    try {
        // 1. 处理数据
        auto old_avatar_fid = _svc_data->setAvatar(session_id, file_id);
        // 2. 通过消息队列发布文件删除消息
        if (old_avatar_fid) {
            api_message::DeleteFileMsg msg;
            msg.add_file_id(*old_avatar_fid);
            bool ret = _publisher->publish(msg.SerializeAsString());
            if (!ret) {
                throw vp_error::VpException(vp_error::VpError::MQ_OP_FAILED);
            }
        }

    } catch (vp_error::VpException &e) {
        ERR("设置头像处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("设置头像处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("设置头像处理成功：{}", request_id);
}
void UserServiceImpl::setNickname(::google::protobuf::RpcController *controller,
                                  const ::api_message::SetNicknameReq *request,
                                  ::api_message::SetNicknameRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &nickname = request->nickname();
    try {
        _svc_data->setNickname(session_id, nickname);
    } catch (vp_error::VpException &e) {
        ERR("设置昵称处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("设置昵称处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("设置昵称处理成功：{}", request_id);
}
void UserServiceImpl::setPassword(::google::protobuf::RpcController *controller,
                                  const ::api_message::SetPasswordReq *request,
                                  ::api_message::SetPasswordRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &password = request->password();
    try {
        _svc_data->setPassword(session_id, password);
    } catch (vp_error::VpException &e) {
        ERR("设置密码处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("设置密码处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("设置密码处理成功：{}", request_id);
}
void UserServiceImpl::setStatus(::google::protobuf::RpcController *controller,
                                const ::api_message::SetUserStatusReq *request,
                                ::api_message::SetUserStatusRsp *response,
                                ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &uid = request->userid();
    const auto &status = request->userstatus();
    try {
        _svc_data->setStatus(session_id, uid, static_cast<vp_data::UserStatus>(status));
    } catch (vp_error::VpException &e) {
        ERR("设置用户状态处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("设置用户状态处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("设置用户状态处理成功：{}", request_id);
}
void UserServiceImpl::getUserInfo(::google::protobuf::RpcController *controller,
                                  const ::api_message::GetUserInfoReq *request,
                                  ::api_message::GetUserInfoRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    std::optional<std::string> uid = std::nullopt;
    if (!request->userid().empty()) {
        uid.emplace(request->userid());
    }
    try {
        auto user = _svc_data->getUserDetail(session_id, uid);
        auto *userInfo = response->mutable_result()->mutable_userinfo();
        userInfo->set_userid(user->user->user_id());
        userInfo->set_email(user->user->email());
        userInfo->set_nickname(user->user->nickname());
        userInfo->set_userstatus((int)user->user->status());
        userInfo->set_userctime(boost::posix_time::to_simple_string(user->user->reg_time()));
        for (const auto &uir : user->identify_roles) {
            userInfo->add_roletype((int)uir.role_type());
            userInfo->add_identitytype((int)uir.identify_type());
        }
        userInfo->set_likecount(user->statistic->video_like_count);
        userInfo->set_playcount(user->statistic->video_play_count);
        userInfo->set_followedcount(user->statistic->follow_count);
        userInfo->set_followercount(user->statistic->follower_count);
        userInfo->set_isfollowing(user->isFollowed);
        if (user->user->avatar()) {
            userInfo->set_avatarfileid(user->user->avatar().get());
        }
        if (user->user->remark()) {
            userInfo->set_usermemo(user->user->remark().get());
        }
    } catch (vp_error::VpException &e) {
        ERR("获取用户信息处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取用户信息处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取用户信息处理成功：{}", request_id);
}
void UserServiceImpl::newAttention(::google::protobuf::RpcController *controller,
                                   const ::api_message::NewFollowReq *request,
                                   ::api_message::NewFollowRsp *response,
                                   ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &uid = request->userid();
    try {
        _svc_data->newFollow(session_id, uid);
    } catch (vp_error::VpException &e) {
        ERR("关注处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("关注处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("关注处理成功：{}", request_id);
}
void UserServiceImpl::delAttention(::google::protobuf::RpcController *controller,
                                   const ::api_message::DelFollowReq *request,
                                   ::api_message::DelFollowRsp *response,
                                   ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &uid = request->userid();
    try {
        _svc_data->delFollow(session_id, uid);
    } catch (vp_error::VpException &e) {
        ERR("取消关注处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("取消关注处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("取消关注处理成功：{}", request_id);
}
void UserServiceImpl::newAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::NewAdminReq *request,
                                       ::api_message::NewAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &adminInfo = request->userinfo();
    try {
        _svc_data->newAdmin(session_id, adminInfo);
    } catch (vp_error::VpException &e) {
        ERR("添加管理员处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("添加管理员处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("添加管理员处理成功：{}", request_id);
}
void UserServiceImpl::delAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::DelAdminReq *request,
                                       ::api_message::DelAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &uid = request->userid();
    try {
        _svc_data->delAdmin(session_id, uid);
    } catch (vp_error::VpException &e) {
        ERR("删除管理员处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("删除管理员处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("删除管理员处理成功：{}", request_id);
}
void UserServiceImpl::setAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::SetAdminReq *request,
                                       ::api_message::SetAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &adminInfo = request->userinfo();
    try {
        _svc_data->setAdmin(session_id, adminInfo);
    } catch (vp_error::VpException &e) {
        ERR("编辑管理员处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("编辑管理员处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("编辑管理员处理成功：{}", request_id);
}
void UserServiceImpl::getAdminByEmail(::google::protobuf::RpcController *controller,
                                      const ::api_message::GetAdminReq *request,
                                      ::api_message::GetAdminRsp *response,
                                      ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &email = request->email();
    try {
        auto admin = _svc_data->getAdmin(session_id, email);
        auto result = response->mutable_result();
        auto userInfo = result->mutable_userinfo();
        userInfo->set_userid(admin->user->user_id());
        if (admin->user->bakname())
            userInfo->set_nickname(admin->user->bakname().get());
        userInfo->set_email(admin->user->email());
        userInfo->set_userstatus((int)admin->user->status());
        if (admin->user->remark())
            userInfo->set_usermemo(admin->user->remark().get());
        userInfo->set_roletype((int)admin->role_type);

    } catch (vp_error::VpException &e) {
        ERR("通过邮箱获取管理员处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("通过邮箱获取管理员处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("通过邮箱获取管理员处理成功：{}", request_id);
}
void UserServiceImpl::getAdminListByStatus(::google::protobuf::RpcController *controller,
                                           const ::api_message::GetAdminListReq *request,
                                           ::api_message::GetAdminListRsp *response,
                                           ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto status = request->userstatus();
    ssize_t page = request->pageindex();
    ssize_t size = request->pagecount();
    try {
        auto adminList = _svc_data->getAdminList(session_id, (vp_data::UserStatus)status, page, size);
        auto result = response->mutable_result();
        result->set_totalcount(adminList->total);
        for (auto &admin : adminList->users) {
            auto userInfo = result->add_userlist();
            userInfo->set_userid(admin.user->user_id());
            if (admin.user->bakname())
                userInfo->set_nickname(admin.user->bakname().get());
            userInfo->set_email(admin.user->email());
            userInfo->set_userstatus((int)admin.user->status());
            userInfo->set_roletype((int)admin.role_type);
            if (admin.user->remark())
                userInfo->set_usermemo(admin.user->remark().get());
        }

    } catch (vp_error::VpException &e) {
        ERR("通过状态获取管理员列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("通过状态获取管理员列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("通过状态获取管理员列表处理成功：{}", request_id);
}

} // namespace svc_user