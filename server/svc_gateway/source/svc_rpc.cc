#include "svc_rpc.h"
#include <google/protobuf/util/json_util.h>

namespace svc_gateway {
HttpServiceImpl::HttpServiceImpl(const std::string &user_svc_name,
                                 const std::string &file_svc_name,
                                 const std::string &video_svc_name,
                                 const ms_scaff::etcd::SvcWatcher::ptr &watcher,
                                 const ms_scaff::rpc::SvcChannels::ptr &channels,
                                 const SvcData::ptr &svc_data)
    : _user_svc_name(user_svc_name),
      _file_svc_name(file_svc_name),
      _video_svc_name(video_svc_name),
      _svc_watcher(watcher),
      _svc_channels(channels),
      _svc_data(svc_data) {}
void HttpServiceImpl::tempLogin(::google::protobuf::RpcController *controller,
                                const ::api_message::TempLoginReq *request,
                                ::api_message::TempLoginRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到临时用户登录请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("临时用户登录失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.tempLogin(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("临时用户登录失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("临时用户登录失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::sessionLogin(::google::protobuf::RpcController *controller,
                                   const ::api_message::SessionLoginReq *request,
                                   ::api_message::SessionLoginRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到会话登录请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("会话登录失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.sessionLogin(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("会话登录失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("会话登录失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::getCode(::google::protobuf::RpcController *controller,
                              const ::api_message::GetCodeReq *request,
                              ::api_message::GetCodeRsp *response,
                              ::google::protobuf::Closure *done) {
    DBG("收到获取验证码请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取验证码失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.getCode(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取验证码失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取验证码失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::vcodeLogin(::google::protobuf::RpcController *controller,
                                 const ::api_message::CodeLoginReq *request,
                                 ::api_message::CodeLoginRsp *response,
                                 ::google::protobuf::Closure *done) {
    DBG("收到验证码登录注册请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("验证码登录注册失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.vcodeLogin(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("验证码登录注册失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("验证码登录注册失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::passwdLogin(::google::protobuf::RpcController *controller,
                                  const ::api_message::PasswordLoginReq *request,
                                  ::api_message::PasswordLoginRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到密码登录请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("密码登录失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.passwdLogin(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("密码登录失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("密码登录失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::logout(::google::protobuf::RpcController *controller,
                             const ::api_message::LogoutReq *request,
                             ::api_message::LogoutRsp *response,
                             ::google::protobuf::Closure *done) {
    DBG("收到退出登录请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("退出登录失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.logout(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("退出登录失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("退出登录失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setAvatar(::google::protobuf::RpcController *controller,
                                const ::api_message::SetAvatarReq *request,
                                ::api_message::SetAvatarRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到设置头像请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("设置用户头像失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.setAvatar(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户头像失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户头像失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setNickname(::google::protobuf::RpcController *controller,
                                  const ::api_message::SetNicknameReq *request,
                                  ::api_message::SetNicknameRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到设置昵称请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("设置用户昵称失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.setNickname(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户昵称失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户昵称失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setPassword(::google::protobuf::RpcController *controller,
                                  const ::api_message::SetPasswordReq *request,
                                  ::api_message::SetPasswordRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到设置密码请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("设置用户密码失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.setPassword(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户密码失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户密码失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setStatus(::google::protobuf::RpcController *controller,
                                const ::api_message::SetUserStatusReq *request,
                                ::api_message::SetUserStatusRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到设置用户状态请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("设置用户状态失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.setStatus(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户状态失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("设置用户状态失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::getUserInfo(::google::protobuf::RpcController *controller,
                                  const ::api_message::GetUserInfoReq *request,
                                  ::api_message::GetUserInfoRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到获取用户信息请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取用户信息失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.getUserInfo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取用户信息失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取用户信息失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::newAttention(::google::protobuf::RpcController *controller,
                                   const ::api_message::NewFollowReq *request,
                                   ::api_message::NewFollowRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到关注用户请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("关注用户失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.newAttention(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("关注用户失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("关注用户失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::delAttention(::google::protobuf::RpcController *controller,
                                   const ::api_message::DelFollowReq *request,
                                   ::api_message::DelFollowRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到取消关注请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("取消关注失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.delAttention(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("取消关注失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("取消关注失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::newAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::NewAdminReq *request,
                                       ::api_message::NewAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    DBG("收到新增管理员请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("新增管理员失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.newAdministrator(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增管理员失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增管理员失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::delAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::DelAdminReq *request,
                                       ::api_message::DelAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    DBG("收到删除管理员请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("删除管理员失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.delAdministrator(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("删除管理员失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("删除管理员失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setAdministrator(::google::protobuf::RpcController *controller,
                                       const ::api_message::SetAdminReq *request,
                                       ::api_message::SetAdminRsp *response,
                                       ::google::protobuf::Closure *done) {
    DBG("收到编辑管理员请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("编辑管理员失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.setAdministrator(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("编辑管理员失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("编辑管理员失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::getAdminByEmail(::google::protobuf::RpcController *controller,
                                      const ::api_message::GetAdminReq *request,
                                      ::api_message::GetAdminRsp *response,
                                      ::google::protobuf::Closure *done) {
    DBG("收到通过邮箱获取管理员信息请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("通过邮箱获取管理员失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.getAdminByEmail(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("通过邮箱获取管理员信息失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("通过邮箱获取管理员信息失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::getAdminListByStatus(::google::protobuf::RpcController *controller,
                                           const ::api_message::GetAdminListReq *request,
                                           ::api_message::GetAdminListRsp *response,
                                           ::google::protobuf::Closure *done) {
    DBG("收到获取指定状态的管理员列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_user_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _user_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取指定状态的管理员列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::UserService_Stub stub(channel.get());
        stub.getAdminListByStatus(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取指定状态的管理员列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取指定状态的管理员列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}

void HttpServiceImpl::uploadPhoto(::google::protobuf::RpcController *controller,
                                  const ::api_message::HttpUploadImageReq *request,
                                  ::api_message::HttpUploadImageRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到上传图片请求...");
    auto http_ctrl = static_cast<brpc::Controller *>(controller);
    const std::string *request_id = http_ctrl->http_request().uri().GetQuery("requestId");
    auto err_response = [=](vp_error::VpError e) {
        api_message::UploadImageRsp rsp;
        rsp.set_errorcode((int)e);
        rsp.set_errormsg(vp_error_to_string(e));
        if (request_id) rsp.set_requestid(*request_id);
        http_ctrl->http_response().set_status_code(500);
        http_ctrl->http_response().set_content_type("application/json");
        std::string json;
        google::protobuf::util::MessageToJsonString(rsp, &json);
        http_ctrl->response_attachment().append(json);
    };
    try {
        // 1. 解析http请求,提取会话id进行鉴权
        const std::string uri = http_ctrl->http_request().uri().path();
        const std::string *session_id = http_ctrl->http_request().uri().GetQuery("sessionId");
        if (!session_id) throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        _svc_data->judgePermission(*session_id, uri);
        // 2. 提取文件类型和数据
        const std::string mime = http_ctrl->http_request().content_type();
        auto &body = http_ctrl->request_attachment();
        // 3. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_file_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _file_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        // 4. 组织rpc请求对象
        api_message::UploadImageReq *rpc_req = new api_message::UploadImageReq();
        api_message::UploadImageRsp *rpc_rsp = new api_message::UploadImageRsp();
        if (request_id) rpc_req->set_requestid(*request_id);
        rpc_req->set_sessionid(*session_id);
        auto file_info = rpc_req->mutable_fileinfo();
        file_info->set_filemime(mime);
        file_info->set_filedata(body.to_string());

        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            std::unique_ptr<api_message::UploadImageReq> req_guard(rpc_req);
            std::unique_ptr<api_message::UploadImageRsp> rsp_guard(rpc_rsp);
            if (ctrl->Failed()) {
                ERR("上传图片失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
                return;
            }
            if (rpc_rsp->errorcode() != 0) {
                ERR("上传图片失败：{}", rpc_rsp->errormsg());
                err_response((vp_error::VpError)rpc_rsp->errorcode());
                return;
            }
            // 如果子服务响应成功，将rpc响应转换为http响应返回客户端
            http_ctrl->http_response().set_status_code(200);
            http_ctrl->http_response().set_content_type("application/json");
            std::string json;
            google::protobuf::util::MessageToJsonString(*rpc_rsp, &json);
            http_ctrl->response_attachment().append(json);
        });
        // 发起rpc请求
        api_message::FileService_Stub stub(channel.get());
        stub.uploadPhoto(ctrl, rpc_req, rpc_rsp, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("上传图片失败：{}", e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("上传图片失败：{}", e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::downloadPhoto(::google::protobuf::RpcController *controller,
                                    const ::api_message::HttpDownloadImageReq *request,
                                    ::api_message::HttpDownloadImageRsp *response,
                                    ::google::protobuf::Closure *done) {
    DBG("收到下载图片请求...");
    auto http_ctrl = static_cast<brpc::Controller *>(controller);
    const std::string *request_id = http_ctrl->http_request().uri().GetQuery("requestId");
    const std::string *session_id = http_ctrl->http_request().uri().GetQuery("sessionId");
    auto err_response = [=](vp_error::VpError e) {
        api_message::DownloadImageRsp rsp;
        rsp.set_errorcode((int)e);
        rsp.set_errormsg(vp_error_to_string(e));
        if (request_id) rsp.set_requestid(*request_id);
        http_ctrl->http_response().set_status_code(500);
        http_ctrl->http_response().set_content_type("application/json");
        std::string json;
        google::protobuf::util::MessageToJsonString(rsp, &json);
        http_ctrl->response_attachment().append(json);
    };
    try {
        // // 1. 解析http请求,提取会话id进行鉴权
        // const std::string uri = http_ctrl->http_request().uri().path();
        // const std::string *session_id = http_ctrl->http_request().uri().GetQuery("sessionId");
        // if (!session_id) throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        // _svc_data->judgePermission(*session_id, uri);

        // 2. 提取图片文件id
        const std::string *file_id = http_ctrl->http_request().uri().GetQuery("fileId");
        if (!file_id) throw vp_error::VpException(vp_error::VpError::CLIENT_REQUEST_PARAM_INVALID);
        // 3. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_file_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _file_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        // 4. 组织rpc请求对象
        api_message::DownloadImageReq *rpc_req = new api_message::DownloadImageReq();
        api_message::DownloadImageRsp *rpc_rsp = new api_message::DownloadImageRsp();
        if (request_id) rpc_req->set_requestid(*request_id);
        if (session_id) rpc_req->set_sessionid(*session_id);
        rpc_req->set_fileid(*file_id);

        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            std::unique_ptr<api_message::DownloadImageReq> req_guard(rpc_req);
            std::unique_ptr<api_message::DownloadImageRsp> rsp_guard(rpc_rsp);
            if (ctrl->Failed()) {
                ERR("下载图片失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
                return;
            }
            if (rpc_rsp->errorcode() != 0) {
                ERR("下载图片失败：{}", rpc_rsp->errormsg());
                err_response((vp_error::VpError)rpc_rsp->errorcode());
                return;
            }
            // 如果子服务响应成功，将rpc响应转换为http响应返回客户端
            http_ctrl->http_response().set_status_code(200);
            http_ctrl->http_response().set_content_type(rpc_rsp->result().filemime());
            http_ctrl->response_attachment().append(rpc_rsp->result().filedata());
        });
        // 发起rpc请求
        api_message::FileService_Stub stub(channel.get());
        stub.downloadPhoto(ctrl, rpc_req, rpc_rsp, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("下载图片失败：{}", e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("下载图片失败：{}", e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::uploadVideo(::google::protobuf::RpcController *controller,
                                  const ::api_message::HttpUploadVideoReq *request,
                                  ::api_message::HttpUploadVideoRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到上传视频请求...");
    brpc::ClosureGuard guard(done);
    auto http_ctrl = static_cast<brpc::Controller *>(controller);
    const std::string *request_id = http_ctrl->http_request().uri().GetQuery("requestId");
    auto err_response = [=](vp_error::VpError e) {
        api_message::UploadVideoRsp rsp;
        rsp.set_errorcode((int)e);
        rsp.set_errormsg(vp_error_to_string(e));
        if (request_id) rsp.set_requestid(*request_id);
        http_ctrl->http_response().set_status_code(500);
        http_ctrl->http_response().set_content_type("application/json");
        std::string json;
        google::protobuf::util::MessageToJsonString(rsp, &json);
        http_ctrl->response_attachment().append(json);
    };
    try {
        // 1. 解析http请求,提取会话id进行鉴权
        const std::string uri = http_ctrl->http_request().uri().path();
        const std::string *session_id = http_ctrl->http_request().uri().GetQuery("sessionId");
        if (!session_id) throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        _svc_data->judgePermission(*session_id, uri);
        // 2. 提取文件类型和数据
        const std::string mime = http_ctrl->http_request().content_type();
        auto &body = http_ctrl->request_attachment();
        // 3. 组织rpc请求对象
        api_message::UploadVideoReq rpc_req;
        api_message::UploadVideoRsp rpc_rsp;
        if (request_id) rpc_req.set_requestid(*request_id);
        rpc_req.set_sessionid(*session_id);
        auto file_info = rpc_req.mutable_fileinfo();
        file_info->set_filemime(mime);
        file_info->set_filedata(body.to_string());
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        // 改用HTTP协议进行大数据传输 -- 这里不能再直接获取通信信道,而是获取一个服务节点地址,然后创建HTTP信道发起HTTP请求
        auto node_addr = _svc_channels->getNodeAddr(_file_svc_name);
        if (!node_addr) {
            ERR("未找到服务节点：{}", _file_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        // 5. 创建HTTP信道
        brpc::ChannelOptions options;
        options.protocol = brpc::PROTOCOL_HTTP;
        options.connect_timeout_ms = 5000;
        options.timeout_ms = 300000;
        brpc::Channel channel;
        channel.Init(node_addr->c_str(), &options);
        // 6. 填充HTTP请求数据
        brpc::Controller cntl;
        cntl.http_request().set_method(brpc::HTTP_METHOD_POST);
        cntl.http_request().uri().set_path("/FileService/uploadVideo");
        cntl.http_request().set_content_type("application/protobuf");
        cntl.request_attachment().append(rpc_req.SerializeAsString());
        // 7. 发起HTTP请求
        channel.CallMethod(nullptr, &cntl, nullptr, nullptr, nullptr);
        if (cntl.Failed()) {
            ERR("上传视频失败");
            throw vp_error::VpException(vp_error::VpError::RPC_REQUEST_FAILED);
        }
        // 对响应正文进行反序列化
        bool ret = rpc_rsp.ParseFromString(cntl.response_attachment().to_string());
        if (!ret) {
            ERR("上传视频失败");
            throw vp_error::VpException(vp_error::VpError::RPC_REQUEST_FAILED);
        }
        // 判断响应状态码与子服务业务错误码
        if (cntl.http_response().status_code() != 200 || rpc_rsp.errorcode() != 0) {
            ERR("上传视频失败：{}", rpc_rsp.errormsg());
            throw vp_error::VpException(rpc_rsp.errorcode() != 0 ? (vp_error::VpError)rpc_rsp.errorcode() : vp_error::VpError::RPC_REQUEST_FAILED);
        }

        http_ctrl->http_response().set_status_code(200);
        http_ctrl->http_response().set_content_type("application/json");
        std::string json;
        google::protobuf::util::MessageToJsonString(rpc_rsp, &json);
        http_ctrl->response_attachment().append(json);

    } catch (vp_error::VpException &e) {
        ERR("上传视频失败：{}", e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        ERR("上传视频失败：{}", e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::downloadVideo(::google::protobuf::RpcController *controller,
                                    const ::api_message::HttpDownloadVideoReq *request,
                                    ::api_message::HttpDownloadVideoRsp *response,
                                    ::google::protobuf::Closure *done) {
    DBG("收到下载视频请求...");
    auto http_ctrl = static_cast<brpc::Controller *>(controller);
    const std::string *request_id = http_ctrl->http_request().uri().GetQuery("requestId");
    const std::string *session_id = http_ctrl->http_request().uri().GetQuery("sessionId");
    auto err_response = [=](vp_error::VpError e) {
        api_message::DownloadVideoRsp rsp;
        rsp.set_errorcode((int)e);
        rsp.set_errormsg(vp_error_to_string(e));
        if (request_id) rsp.set_requestid(*request_id);
        http_ctrl->http_response().set_status_code(500);
        http_ctrl->http_response().set_content_type("application/json");
        std::string json;
        google::protobuf::util::MessageToJsonString(rsp, &json);
        http_ctrl->response_attachment().append(json);
    };
    try {
        // 1. 解析http请求,提取会话id进行鉴权
        const std::string uri = http_ctrl->http_request().uri().path();
        // if (!session_id) throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        // _svc_data->judgePermission(*session_id, uri);
        // 2. 提取视频文件id
        const std::string *file_id = http_ctrl->http_request().uri().GetQuery("fileId");
        if (!file_id) throw vp_error::VpException(vp_error::VpError::CLIENT_REQUEST_PARAM_INVALID);
        // 3. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_file_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _file_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        // 4. 组织rpc请求对象
        api_message::DownloadVideoReq *rpc_req = new api_message::DownloadVideoReq();
        api_message::DownloadVideoRsp *rpc_rsp = new api_message::DownloadVideoRsp();
        if (request_id) rpc_req->set_requestid(*request_id);
        if (session_id) rpc_req->set_sessionid(*session_id);
        rpc_req->set_fileid(*file_id);

        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            std::unique_ptr<api_message::DownloadVideoReq> req_guard(rpc_req);
            std::unique_ptr<api_message::DownloadVideoRsp> rsp_guard(rpc_rsp);
            if (ctrl->Failed()) {
                ERR("下载视频失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
                return;
            }
            if (rpc_rsp->errorcode() != 0) {
                ERR("下载视频失败：{}", rpc_rsp->errormsg());
                err_response((vp_error::VpError)rpc_rsp->errorcode());
                return;
            }
            // 如果子服务响应成功，将rpc响应转换为http响应返回客户端
            http_ctrl->http_response().set_status_code(200);
            http_ctrl->http_response().set_content_type(rpc_rsp->result().filemime());
            http_ctrl->response_attachment().append(rpc_rsp->result().filedata());
        });
        // 发起rpc请求
        api_message::FileService_Stub stub(channel.get());
        stub.downloadVideo(ctrl, rpc_req, rpc_rsp, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("下载视频失败：{}", e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("下载视频失败：{}", e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::newVideo(::google::protobuf::RpcController *controller,
                               const ::api_message::NewVideoReq *request,
                               ::api_message::NewVideoRsp *response,
                               ::google::protobuf::Closure *done) {
    DBG("收到新增视频请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("新增视频失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.newVideo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增视频失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增视频失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::removeVideo(::google::protobuf::RpcController *controller,
                                  const ::api_message::RemoveVideoReq *request,
                                  ::api_message::RemoveVideoRsp *response,
                                  ::google::protobuf::Closure *done) {
    DBG("收到删除视频请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("删除视频失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.removeVideo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("删除视频失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("删除视频失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::judgeLike(::google::protobuf::RpcController *controller,
                                const ::api_message::JudgeLikeReq *request,
                                ::api_message::JudgeLikeRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到判断视频点赞请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("新增视频失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.judgeLike(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("判断视频点赞失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("判断视频点赞失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setLike(::google::protobuf::RpcController *controller,
                              const ::api_message::setLikeReq *request,
                              ::api_message::setLikeRsp *response,
                              ::google::protobuf::Closure *done) {
    DBG("收到视频点赞请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("视频点赞失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.setLike(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频点赞失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频点赞失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::setPlay(::google::protobuf::RpcController *controller,
                              const ::api_message::PlayVideoReq *request,
                              ::api_message::PlayVideoRsp *response,
                              ::google::protobuf::Closure *done) {
    DBG("收到视频播放请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("视频播放失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.setPlay(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频播放失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频播放失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::newBarrage(::google::protobuf::RpcController *controller,
                                 const ::api_message::newBarrageReq *request,
                                 ::api_message::newBarrageRsp *response,
                                 ::google::protobuf::Closure *done) {
    DBG("收到新增弹幕请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("新增弹幕失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.newBarrage(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增弹幕失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("新增弹幕失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::getBarrage(::google::protobuf::RpcController *controller,
                                 const ::api_message::getBarrageListReq *request,
                                 ::api_message::getBarrageListRsp *response,
                                 ::google::protobuf::Closure *done) {
    DBG("收到获取弹幕列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取弹幕列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.getBarrage(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取弹幕列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取弹幕列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::checkVideo(::google::protobuf::RpcController *controller,
                                 const ::api_message::checkVideoReq *request,
                                 ::api_message::checkVideoRsp *response,
                                 ::google::protobuf::Closure *done) {
    DBG("收到视频审核请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("视频审核失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.checkVideo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频审核失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频审核失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::saleVideo(::google::protobuf::RpcController *controller,
                                const ::api_message::saleVideoReq *request,
                                ::api_message::saleVideoRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到视频上架请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("视频上架失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.saleVideo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频上架失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频上架失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::haltVideo(::google::protobuf::RpcController *controller,
                                const ::api_message::haltVideoReq *request,
                                ::api_message::haltVideoRsp *response,
                                ::google::protobuf::Closure *done) {
    DBG("收到视频下架请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("视频下架失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.haltVideo(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频下架失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("视频下架失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::userVideoList(::google::protobuf::RpcController *controller,
                                    const ::api_message::userVideoListReq *request,
                                    ::api_message::userVideoListRsp *response,
                                    ::google::protobuf::Closure *done) {
    DBG("收到获取用户视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取用户视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.userVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取用户视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取用户视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::statusVideoList(::google::protobuf::RpcController *controller,
                                      const ::api_message::StatusVideoListReq *request,
                                      ::api_message::StatusVideoListRsp *response,
                                      ::google::protobuf::Closure *done) {
    DBG("收到获取状态视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取状态视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.statusVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取状态视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取状态视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::allVideoList(::google::protobuf::RpcController *controller,
                                   const ::api_message::AllVideoListReq *request,
                                   ::api_message::AllVideoListRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到获取主页视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取主页视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.allVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取主页视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取主页视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::typeVideoList(::google::protobuf::RpcController *controller,
                                    const ::api_message::TypeVideoListReq *request,
                                    ::api_message::TypeVideoListRsp *response,
                                    ::google::protobuf::Closure *done) {
    DBG("收到获取分类视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取分类视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.typeVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取分类视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取分类视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::tagVideoList(::google::protobuf::RpcController *controller,
                                   const ::api_message::TagVideoListReq *request,
                                   ::api_message::TagVideoListRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到获取标签视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("获取标签视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.tagVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取标签视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("获取标签视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
void HttpServiceImpl::keyVideoList(::google::protobuf::RpcController *controller,
                                   const ::api_message::keyVideoListReq *request,
                                   ::api_message::keyVideoListRsp *response,
                                   ::google::protobuf::Closure *done) {
    DBG("收到搜索视频列表请求...");
    const std::string &request_id = request->requestid();
    auto err_response = [=](vp_error::VpError e) {
        response->set_errorcode((int)e);
        response->set_errormsg(vp_error_to_string(e));
        response->set_requestid(request_id);
    };
    try {
        // 1. 提取会话id
        const std::string &session_id = request->sessionid();
        // 2. 提取请求uri
        const std::string uri = static_cast<brpc::Controller *>(controller)->http_request().uri().path();
        // 3. 对请求进行鉴权
        _svc_data->judgePermission(session_id, uri);
        // 4. 获取子服务信道，向子服务转发请求(异步处理，需要编写回调函数处理rpc响应--将响应转发给客户端)
        ms_scaff::rpc::ChannelPtr channel = _svc_channels->getNode(_video_svc_name);
        if (channel == nullptr) {
            ERR("未找到服务节点：{}", _video_svc_name);
            throw vp_error::VpException(vp_error::VpError::SERVICE_NOT_FOUND);
        }
        brpc::Controller *ctrl = new brpc::Controller();
        auto closure = ms_scaff::rpc::ClosureFactory::create([=]() {
            brpc::ClosureGuard guard(done);
            std::unique_ptr<brpc::Controller> ctrl_guard(ctrl);
            if (ctrl_guard->Failed()) {
                ERR("搜索视频列表失败");
                err_response(vp_error::VpError::RPC_REQUEST_FAILED);
            }
        });
        // 发起rpc请求
        api_message::VideoService_Stub stub(channel.get());
        stub.keyVideoList(ctrl, request, response, closure);
    } catch (vp_error::VpException &e) {
        brpc::ClosureGuard guard(done);
        ERR("搜索视频列表失败：{}-{}", request_id, e.what());
        err_response(e.error());
    } catch (std::exception &e) {
        brpc::ClosureGuard guard(done);
        ERR("搜索视频列表失败：{}-{}", request_id, e.what());
        err_response(vp_error::VpError::SERVER_ERROR);
    }
}
} // namespace svc_gateway
