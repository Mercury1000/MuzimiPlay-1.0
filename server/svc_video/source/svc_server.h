#pragma once
#include "svc_rpc.h"
#include "svc_data.h"
#include <microservice_scaffold/etcd.h>

namespace svc_video {
class VideoServer {
    public:
    using ptr = std::shared_ptr<VideoServer>;
    VideoServer(std::shared_ptr<brpc::Server> &server, const ms_scaff::etcd::SvcProvider::ptr &registry);
    void start();

    private:
    std::shared_ptr<brpc::Server> _server;
    ms_scaff::etcd::SvcProvider::ptr _registry;
};

struct registry_settings {
    std::string reg_center_addr;
    std::string svc_name;
    std::string svc_addr;
};

class VideoServerBuilder {
    public:
    VideoServerBuilder() = default;
    ~VideoServerBuilder() = default;
    VideoServer::ptr build();
    VideoServerBuilder &withListenPort(unsigned int listen_port);
    VideoServerBuilder &withMqUrl(const std::string &mq_url);
    VideoServerBuilder &withElasticUrl(const std::string &elastic_url);
    VideoServerBuilder &withRegistrySettings(const registry_settings &registry_settings);
    VideoServerBuilder &withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings);
    VideoServerBuilder &withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings);
    VideoServerBuilder &withDeleteCacheDeclareSettings(const std::string &delete_queue_info_jsonStr);
    VideoServerBuilder &withCacheToDBDeclareSettings(const std::string &cache_to_db_queue_info_jsonStr);
    VideoServerBuilder &withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr);
    VideoServerBuilder &withVideoTranscodeDeclareSettings(const std::string &video_transcode_queue_info_jsonStr);

    private:
    unsigned int _listen_port;
    std::string _mq_url;
    std::string _elastic_url;
    registry_settings _registry_settings;
    ms_scaff::odb::mysql_settings _mysql_settings;
    ms_scaff::redis::redis_settings _redis_settings;
    ms_scaff::mq::declare_settings _delete_cache_declare_settings;
    ms_scaff::mq::declare_settings _cache_to_db_declare_settings;
    ms_scaff::mq::declare_settings _del_file_declare_settings;
    ms_scaff::mq::declare_settings _video_transcode_declare_settings;
};

} // namespace svc_video