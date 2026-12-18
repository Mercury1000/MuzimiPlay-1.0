#pragma once
#include <base.pb.h>
#include <file.pb.h>
#include <microservice_scaffold/rpc.h>
#include <svc_data.h>

namespace svc_file {
class FileServiceImpl : public api_message::FileService {
    public:
    FileServiceImpl(const SvcData::ptr &svc_data);
    void uploadPhoto(::google::protobuf::RpcController *controller,
                     const ::api_message::UploadImageReq *request,
                     ::api_message::UploadImageRsp *response,
                     ::google::protobuf::Closure *done) override;
    void downloadPhoto(::google::protobuf::RpcController *controller,
                       const ::api_message::DownloadImageReq *request,
                       ::api_message::DownloadImageRsp *response,
                       ::google::protobuf::Closure *done) override;
    void uploadVideo(::google::protobuf::RpcController *controller,
                     const ::api_message::HttpUploadVideoReq *request,
                     ::api_message::HttpUploadVideoRsp *response,
                     ::google::protobuf::Closure *done) override;
    void downloadVideo(::google::protobuf::RpcController *controller,
                       const ::api_message::DownloadVideoReq *request,
                       ::api_message::DownloadVideoRsp *response,
                       ::google::protobuf::Closure *done) override;

    private:
    static const size_t uuid_size;
    SvcData::ptr _svc_data;
};
} // namespace svc_file