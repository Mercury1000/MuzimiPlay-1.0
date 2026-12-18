#pragma once
#include "svc_rpc.h"
#include "svc_data.h"
#include <microservice_scaffold/etcd.h>

namespace svc_user {

class UserServer {
    public:
    using ptr = std::shared_ptr<UserServer>;
    UserServer(std::shared_ptr<brpc::Server> &server, const ms_scaff::etcd::SvcProvider::ptr &registry);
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

class UserServerBuilder {
    public:
    UserServerBuilder() = default;
    ~UserServerBuilder() = default;
    UserServer::ptr build();
    UserServerBuilder &withListenPort(unsigned int listen_port);
    UserServerBuilder &withMqUrl(const std::string &mq_url);
    UserServerBuilder &withRegistrySettings(const registry_settings &registry_settings);
    UserServerBuilder &withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings);
    UserServerBuilder &withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings);
    UserServerBuilder &withDeleteCacheDeclareSettings(const std::string &delete_cache_queue_info_jsonStr);
    UserServerBuilder &withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr);
    UserServerBuilder &withEmailSettings(const ms_scaff::mail::mail_settings &mail_settings);

    private:
    unsigned int _listen_port;
    std::string _mq_url;
    registry_settings _registry_settings;
    ms_scaff::odb::mysql_settings _mysql_settings;
    ms_scaff::redis::redis_settings _redis_settings;
    ms_scaff::mq::declare_settings _delete_cache_declare_settings;
    ms_scaff::mq::declare_settings _del_file_declare_settings;
    ms_scaff::mail::mail_settings _mail_settings;
};

} // namespace svc_user