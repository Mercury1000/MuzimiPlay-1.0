#include "svc_server.h"

namespace svc_transcode {

TranscodeServer::TranscodeServer(TranscodeMq::ptr &transcode_mq, ms_scaff::mq::MQClient::ptr &mq_client)
    : _transcode_mq(transcode_mq), _mq_client(mq_client) {}

void TranscodeServer::wait() {
    _mq_client->wait();
}
TranscodeServer::ptr TranscodeServerBuilder::build() {
    ms_scaff::fdfs::FDFSClient::init(_fdfs_settings);
    std::filesystem::create_directories(_temp_path);
    auto svc_data = std::make_shared<svc_transcode::SvcData>(_mysql_settings);
    auto transcoder = std::make_shared<ms_scaff::hls::HlsTranscoder>(_hls_settings);
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(_mq_url);
    auto transcode_mq = std::make_shared<svc_transcode::TranscodeMq>(svc_data, _base_url, _temp_path, transcoder, mq_client, _mq_declare_settings);
    return std::make_shared<TranscodeServer>(transcode_mq, mq_client);
}
TranscodeServerBuilder &TranscodeServerBuilder::withMqUrl(const std::string &mq_url) {
    _mq_url = mq_url;
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withBaseUrl(const std::string &base_url) {
    _base_url = base_url;
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withTempPath(const std::string &temp_path) {
    _temp_path = temp_path;
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings) {
    _mysql_settings = mysql_settings;
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withFdfsSettings(const ms_scaff::fdfs::fdfs_settings &fdfs_settings) {
    _fdfs_settings = fdfs_settings;
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withMqDeclareSettings(const std::string &mq_queue_info_jsonStr) {
    auto video_transcode_queue_info = ms_scaff::util::JSON::deserialize(mq_queue_info_jsonStr);
    if (!video_transcode_queue_info || !video_transcode_queue_info->isObject()) {
        ERR("video_transcode_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *video_transcode_queue_info;
    _mq_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}
TranscodeServerBuilder &TranscodeServerBuilder::withHlsSettings(const ms_scaff::hls::hls_settings &hls_settings) {
    _hls_settings = hls_settings;
    return *this;
}

} // namespace svc_transcode