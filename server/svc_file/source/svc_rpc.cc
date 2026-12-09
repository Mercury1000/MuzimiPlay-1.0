#include "svc_rpc.h"
#include <microservice_scaffold/fdfs.h>
#include <microservice_scaffold/util.h>
#include "common/error.h"

namespace svc_file {

const size_t FileServiceImpl::uuid_size = 16;

FileServiceImpl::FileServiceImpl(const SvcData::ptr &svc_data) : _svc_data(svc_data) {}

void FileServiceImpl::uploadPhoto(::google::protobuf::RpcController *controller,
                                  const ::api_message::UploadImageReq *request,
                                  ::api_message::UploadImageRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求： 请求ID 、会话ID 、文件数据、文件mime
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    auto fileInfo = request->fileinfo();
    const std::string &file_mime = fileInfo.filemime();
    const std::string &file_data = fileInfo.filedata();
    try { // 2. 通过会话ID获取用户ID
        auto p_user_id = _svc_data->getSessionUser(session_id);
        if (!p_user_id) {
            throw vp_error::VpException(vp_error::VpError::INVALID_SESSION);
        }
        // 3. 将文件数据上传到Fdfs文件服务器，并获取Fdfs文件id作为存储路径Path
        if (file_data.empty()) {
            throw vp_error::VpException(vp_error::VpError::INVALID_FILE_DATA);
        }
        size_t file_size = file_data.size();
        auto p_file_path = ms_scaff::fdfs::FDFSClient::upload_from_buff(file_data);
        if (!p_file_path) {
            throw vp_error::VpException(vp_error::VpError::UPLOAD_TO_FDFS_FAILED);
        }
        // 4. 生成文件ID并将文件元信息保存到数据库
        vp_data::File file_meta;
        std::string file_id = ms_scaff::util::RANDOM::code(uuid_size);
        file_meta.set_file_id(file_id);
        file_meta.set_mime(file_mime);
        file_meta.set_size(file_size);
        file_meta.set_path(*p_file_path);
        file_meta.set_uploader_uid(*p_user_id);
        bool ret = _svc_data->newFileMeta(file_meta);
        if (!ret) {
            throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        // 5. 返回成功响应: 文件ID
        auto *result = response->mutable_result();
        result->set_fileid(file_id);
    } catch (vp_error::VpException &e) {
        ERR("图像文件上传处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("图像文件上传处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("图像文件上传处理成功：{}", request_id);
}

void FileServiceImpl::downloadPhoto(::google::protobuf::RpcController *controller,
                                    const ::api_message::DownloadImageReq *request,
                                    ::api_message::DownloadImageRsp *response,
                                    ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1. 解析请求： 请求ID 、文件ID
    const std::string &request_id = request->requestid();
    const std::string &file_id = request->fileid();
    try {
        // 2. 从数据库中查询文件元信息
        auto p_file_meta = _svc_data->getFileMeta(file_id);
        if (!p_file_meta) {
            throw vp_error::VpException(vp_error::VpError::FILE_NOT_FOUND);
        }
        const std::string &file_path = p_file_meta->path();
        // 3. 从Fdfs文件服务器下载文件数据
        std::string file_data;
        bool ret = ms_scaff::fdfs::FDFSClient::download_to_buff(file_path, file_data);
        if (!ret) {
            throw vp_error::VpException(vp_error::VpError::DOWNLOAD_FROM_FDFS_FAILED);
        }
        // 4. 返回成功响应: 文件数据
        auto *result = response->mutable_result();
        result->set_filedata(file_data);
        result->set_filemime(p_file_meta->mime());
        result->set_filesize(p_file_meta->size());
        result->set_uploader(p_file_meta->uploader_uid());
    } catch (vp_error::VpException &e) {
        ERR("文件下载处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("文件下载处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("文件下载处理成功：{}", request_id);
}

void FileServiceImpl::uploadVideo(::google::protobuf::RpcController *controller,
                                  const ::api_message::UploadVideoReq *request,
                                  ::api_message::UploadVideoRsp *response,
                                  ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1.解析请求： 请求ID 、会话ID 、文件数据、文件mime
    const std::string &request_id = request->requestid();
    const std::string &session_id = request->sessionid();
    auto fileInfo = request->fileinfo();
    const std::string &file_mime = fileInfo.filemime();
    const std::string &file_data = fileInfo.filedata();
    try { // 2. 通过会话ID获取用户ID
        auto p_user_id = _svc_data->getSessionUser(session_id);
        if (!p_user_id) {
            throw vp_error::VpException(vp_error::VpError::INVALID_SESSION);
        }
        // 3. 将文件数据上传到Fdfs文件服务器，并获取Fdfs文件id作为存储路径Path
        if (file_data.empty()) {
            throw vp_error::VpException(vp_error::VpError::INVALID_FILE_DATA);
        }
        size_t file_size = file_data.size();
        auto p_file_path = ms_scaff::fdfs::FDFSClient::upload_from_buff(file_data);
        if (!p_file_path) {
            throw vp_error::VpException(vp_error::VpError::UPLOAD_TO_FDFS_FAILED);
        }
        // 4. 生成文件ID并将文件元信息保存到数据库
        vp_data::File file_meta;
        std::string file_id = ms_scaff::util::RANDOM::code(uuid_size);
        file_meta.set_file_id(file_id);
        file_meta.set_mime(file_mime);
        file_meta.set_size(file_size);
        file_meta.set_path(*p_file_path);
        file_meta.set_uploader_uid(*p_user_id);
        bool ret = _svc_data->newFileMeta(file_meta);
        if (!ret) {
            throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
        }
        // 5. 返回成功响应: 文件ID
        auto *result = response->mutable_result();
        result->set_fileid(file_id);
    } catch (vp_error::VpException &e) {
        ERR("视频文件上传处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("视频文件上传处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("视频文件上传处理成功：{}", request_id);
}

void FileServiceImpl::downloadVideo(::google::protobuf::RpcController *controller,
                                    const ::api_message::DownloadVideoReq *request,
                                    ::api_message::DownloadVideoRsp *response,
                                    ::google::protobuf::Closure *done) {
    brpc::ClosureGuard guard(done);
    vp_error::VpError code = vp_error::VpError::SUCCESS;
    // 1. 解析请求： 请求ID 、文件ID
    const std::string &request_id = request->requestid();
    const std::string &file_id = request->fileid();
    try {
        // 2. 从数据库中查询文件元信息
        auto p_file_meta = _svc_data->getFileMeta(file_id);
        if (!p_file_meta) {
            throw vp_error::VpException(vp_error::VpError::FILE_NOT_FOUND);
        }
        const std::string &file_path = p_file_meta->path();
        // 3. 从Fdfs文件服务器下载文件数据
        std::string file_data;
        bool ret = ms_scaff::fdfs::FDFSClient::download_to_buff(file_path, file_data);
        if (!ret) {
            throw vp_error::VpException(vp_error::VpError::DOWNLOAD_FROM_FDFS_FAILED);
        }
        // 4. 返回成功响应: 文件数据
        auto *result = response->mutable_result();
        result->set_filedata(file_data);
        result->set_filemime(p_file_meta->mime());
        result->set_filesize(p_file_meta->size());
        result->set_uploader(p_file_meta->uploader_uid());
    } catch (vp_error::VpException &e) {
        ERR("文件下载处理失败：{}-{}", request_id, e.what());
        code = e.error();
    } catch (std::exception &e) {
        ERR("文件下载处理失败：{}-{}", request_id, e.what());
        code = vp_error::VpError::SERVER_ERROR;
    }
    response->set_errorcode((int)code);
    response->set_errormsg(vp_error_to_string(code));
    response->set_requestid(request_id);
    if (code == vp_error::VpError::SUCCESS)
        DBG("文件下载处理成功：{}", request_id);
}

} // namespace svc_file