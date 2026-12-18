#pragma once
#include "svc_mq.h"

namespace svc_transcode {

class TranscodeServer {
    public:
    using ptr = std::shared_ptr<TranscodeServer>;
    TranscodeServer(TranscodeMq::ptr &transcode_mq, ms_scaff::mq::MQClient::ptr &mq_client);
    void wait();

    private:
    TranscodeMq::ptr _transcode_mq;
    ms_scaff::mq::MQClient::ptr _mq_client;
};

class TranscodeServerBuilder {
    public:
    using ptr = std::shared_ptr<TranscodeServerBuilder>;
    TranscodeServerBuilder() = default;
    TranscodeServer::ptr build();
    TranscodeServerBuilder &withMqUrl(const std::string &mq_url);
    TranscodeServerBuilder &withBaseUrl(const std::string &base_url);
    TranscodeServerBuilder &withTempPath(const std::string &temp_path);
    TranscodeServerBuilder &withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings);
    TranscodeServerBuilder &withFdfsSettings(const ms_scaff::fdfs::fdfs_settings &fdfs_settings);
    TranscodeServerBuilder &withMqDeclareSettings(const std::string &mq_queue_info_jsonStr);
    TranscodeServerBuilder &withHlsSettings(const ms_scaff::hls::hls_settings &hls_settings);

    private:
    std::string _mq_url;
    std::string _base_url;
    std::string _temp_path;
    ms_scaff::odb::mysql_settings _mysql_settings;
    ms_scaff::mq::declare_settings _mq_declare_settings;
    ms_scaff::fdfs::fdfs_settings _fdfs_settings;
    ms_scaff::hls::hls_settings _hls_settings;
};

} // namespace svc_transcode