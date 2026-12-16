#include "svc_rpc.h"

namespace svc_video {
VideoServiceImpl::VideoServiceImpl(const SvcData::ptr &svc_data) : _svc_data(svc_data) {}

void VideoServiceImpl::newVideo(::google::protobuf::RpcController *controller,
                                const ::api_message::NewVideoReq *request,
                                ::api_message::NewVideoRsp *response,
                                ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &video_info = request->videoinfo();
    try {
        _svc_data->newVideo(session_id, video_info);
    } catch (vp_error::VpException &e) {
        ERR("新增视频处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("新增视频处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("新增视频处理成功：{}", request_id);
}
void VideoServiceImpl::removeVideo(::google::protobuf::RpcController *controller,
                                   const ::api_message::RemoveVideoReq *request,
                                   ::api_message::RemoveVideoRsp *response,
                                   ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        _svc_data->delVideo(session_id, video_id);
    } catch (vp_error::VpException &e) {
        ERR("删除视频处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("删除视频处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("删除视频处理成功：{}", request_id);
}
void VideoServiceImpl::judgeLike(::google::protobuf::RpcController *controller,
                                 const ::api_message::JudgeLikeReq *request,
                                 ::api_message::JudgeLikeRsp *response,
                                 ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        bool is_like = _svc_data->judgeLike(session_id, video_id);
        response->mutable_result()->set_islike(is_like);
    } catch (vp_error::VpException &e) {
        ERR("判断视频是否点赞处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("判断视频是否点赞处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("判断视频是否点赞处理成功：{}", request_id);
}
void VideoServiceImpl::setLike(::google::protobuf::RpcController *controller,
                               const ::api_message::setLikeReq *request,
                               ::api_message::setLikeRsp *response,
                               ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        _svc_data->likeVideo(session_id, video_id);
    } catch (vp_error::VpException &e) {
        ERR("视频点赞操作处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("视频点赞操作处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("视频点赞操作处理成功：{}", request_id);
}
void VideoServiceImpl::setPlay(::google::protobuf::RpcController *controller,
                               const ::api_message::PlayVideoReq *request,
                               ::api_message::PlayVideoRsp *response,
                               ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &video_id = request->videoid();
    try {
        _svc_data->playVideo(video_id);
    } catch (vp_error::VpException &e) {
        ERR("视频播放操作处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("视频播放操作处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("视频播放操作处理成功：{}", request_id);
}
void VideoServiceImpl::newBarrage(::google::protobuf::RpcController *controller,
                                  const ::api_message::newBarrageReq *request,
                                  ::api_message::newBarrageRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    const auto &barrage_info = request->barrageinfo();
    try {
        api_message::BarrageInfo info;
        info.CopyFrom(barrage_info);
        info.set_videoid(video_id);
        _svc_data->newBarrage(session_id, info);
    } catch (vp_error::VpException &e) {
        ERR("新增弹幕处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("新增弹幕处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("新增弹幕处理成功：{}", request_id);
}
void VideoServiceImpl::getBarrage(::google::protobuf::RpcController *controller,
                                  const ::api_message::getBarrageListReq *request,
                                  ::api_message::getBarrageListRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        auto barrage_list = _svc_data->getBarrage(video_id);
        auto result = response->mutable_result();
        for (auto &barrage : barrage_list) {
            auto src = result->add_barragelist();
            src->CopyFrom(barrage);
        }
    } catch (vp_error::VpException &e) {
        ERR("获取弹幕列表失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取弹幕列表失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取弹幕列表处理成功：{}", request_id);
}
void VideoServiceImpl::checkVideo(::google::protobuf::RpcController *controller,
                                  const ::api_message::checkVideoReq *request,
                                  ::api_message::checkVideoRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    const auto &check_result = request->checkresult();
    try {
        _svc_data->checkVideo(session_id, video_id, check_result);
    } catch (vp_error::VpException &e) {
        ERR("审核视频处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("审核视频处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("审核视频处理成功：{}", request_id);
}
void VideoServiceImpl::saleVideo(::google::protobuf::RpcController *controller,
                                 const ::api_message::saleVideoReq *request,
                                 ::api_message::saleVideoRsp *response,
                                 ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        _svc_data->onlineVideo(session_id, video_id);
    } catch (vp_error::VpException &e) {
        ERR("上架视频处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("上架视频处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("上架视频处理成功：{}", request_id);
}
void VideoServiceImpl::haltVideo(::google::protobuf::RpcController *controller,
                                 const ::api_message::haltVideoReq *request,
                                 ::api_message::haltVideoRsp *response,
                                 ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const std::string &video_id = request->videoid();
    try {
        _svc_data->offlineVideo(session_id, video_id);
    } catch (vp_error::VpException &e) {
        ERR("下架视频处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("下架视频处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("下架视频处理成功：{}", request_id);
}
void VideoServiceImpl::userVideoList(::google::protobuf::RpcController *controller,
                                     const ::api_message::userVideoListReq *request,
                                     ::api_message::userVideoListRsp *response,
                                     ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    const auto &page_index = request->pageindex();
    const auto &page_count = request->pagecount();
    std::optional<std::string> user_id;
    if (request->has_userid()) user_id = request->userid();
    vp_data::VideoStatus status = request->has_videostatus() ? (vp_data::VideoStatus)request->videostatus() : vp_data::VideoStatus::ONLINE;
    try {
        auto video_list = _svc_data->getUserPageList(session_id, user_id, status, page_index, page_count);
        response->mutable_result()->CopyFrom(video_list);
    } catch (vp_error::VpException &e) {
        ERR("获取用户视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取用户视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取用户视频列表处理成功：{}", request_id);
}
void VideoServiceImpl::statusVideoList(::google::protobuf::RpcController *controller,
                                       const ::api_message::StatusVideoListReq *request,
                                       ::api_message::StatusVideoListRsp *response,
                                       ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const auto page_index = request->pageindex();
    const auto page_count = request->pagecount();
    const auto status = request->videostatus();
    try {
        auto video_list = _svc_data->getStatusVideoList((vp_data::VideoStatus)status, page_index, page_count);
        auto result = response->mutable_result();
        result->set_totalcount(video_list.first);
        for (auto &video : video_list.second) {
            auto video_info = result->add_videolist();
            video_info->CopyFrom(video);
        }

    } catch (vp_error::VpException &e) {
        ERR("获取状态视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取状态视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取状态视频列表处理成功：{}", request_id);
}
void VideoServiceImpl::allVideoList(::google::protobuf::RpcController *controller,
                                    const ::api_message::AllVideoListReq *request,
                                    ::api_message::AllVideoListRsp *response,
                                    ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const auto page_index = request->pageindex();
    const auto page_count = request->pagecount();
    try {
        auto video_list = _svc_data->getMainPageList(page_index, page_count);
        auto result = response->mutable_result();
        for (auto &video : video_list) {
            auto video_info = result->add_videolist();
            video_info->CopyFrom(video);
        }
    } catch (vp_error::VpException &e) {
        ERR("获取所有视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取所有视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取所有视频列表处理成功：{}", request_id);
}
void VideoServiceImpl::typeVideoList(::google::protobuf::RpcController *controller,
                                     const ::api_message::TypeVideoListReq *request,
                                     ::api_message::TypeVideoListRsp *response,
                                     ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const auto page_index = request->pageindex();
    const auto page_count = request->pagecount();
    const auto category_id = request->videotypeid();
    try {
        auto video_list = _svc_data->getCategoryPageList(category_id, page_index, page_count);
        auto result = response->mutable_result();
        for (auto &video : video_list) {
            auto video_info = result->add_videolist();
            video_info->CopyFrom(video);
        }

    } catch (vp_error::VpException &e) {
        ERR("获取分类视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取分类视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取分类视频列表处理成功：{}", request_id);
}

void VideoServiceImpl::tagVideoList(::google::protobuf::RpcController *controller,
                                    const ::api_message::TagVideoListReq *request,
                                    ::api_message::TagVideoListRsp *response,
                                    ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const auto page_index = request->pageindex();
    const auto page_count = request->pagecount();
    const auto tag_id = request->videotypeid();
    try {
        auto video_list = _svc_data->getTagPageList(tag_id, page_index, page_count);
        auto result = response->mutable_result();
        for (auto &video : video_list) {
            auto video_info = result->add_videolist();
            video_info->CopyFrom(video);
        }
    } catch (vp_error::VpException &e) {
        ERR("获取标签视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取标签视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取标签视频列表处理成功：{}", request_id);
}
void VideoServiceImpl::keyVideoList(::google::protobuf::RpcController *controller,
                                    const ::api_message::keyVideoListReq *request,
                                    ::api_message::keyVideoListRsp *response,
                                    ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求
    const std::string &request_id = request->requestid();
    const auto page_index = request->pageindex();
    const auto page_count = request->pagecount();
    const auto search_key = request->searchkey();
    try {
        auto video_list = _svc_data->getSearchPageList(search_key, page_index, page_count);
        auto result = response->mutable_result();
        for (auto &video : video_list) {
            auto video_info = result->add_videolist();
            video_info->CopyFrom(video);
        }
    } catch (vp_error::VpException &e) {
        ERR("获取搜索视频列表处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("获取搜索视频列表处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("获取搜索视频列表处理成功：{}", request_id);
}
} // namespace svc_video