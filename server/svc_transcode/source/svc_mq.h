#pragma once
#include "svc_data.h"
#include "svc_worker.h"
#include <microservice_scaffold/mq.h>
#include <microservice_scaffold/hls.h>
#include <microservice_scaffold/fdfs.h>
#include <filesystem>

namespace svc_transcode {

class TranscodeMq {
    public:
    using ptr = std::shared_ptr<TranscodeMq>;
    TranscodeMq(const SvcData::ptr &svc_data,
                const std::string &access_url,
                const std::string &temp_path,
                const ms_scaff::hls::HlsTranscoder::ptr &transcoder,
                ms_scaff::mq::MQClient::ptr &mq_client,
                const ms_scaff::mq::declare_settings &declare_settings);
    void transcode(std::string video_id);

    private:
    void callback(const char *data, size_t len);

    private:
    const std::string _access_url;
    const std::string _temp_path;
    SvcData::ptr _svc_data;
    ms_scaff::hls::HlsTranscoder::ptr _transcoder;
    ms_scaff::mq::Subscriber::ptr _subscriber;
    SvcWorker::ptr _worker;
};
} // namespace svc_transcode
