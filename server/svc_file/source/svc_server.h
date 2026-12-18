#pragma once
#include <base.pb.h>
#include <file.pb.h>
#include <message.pb.h>
#include <microservice_scaffold/rpc.h>
#include "svc_data.h"
#include "svc_mq.h"
#include "svc_rpc.h"
#include <microservice_scaffold/etcd.h>

namespace svc_file {
class FileServer {
    public:
    using ptr = std::shared_ptr<FileServer>;
    void start();
    ~FileServer();

    private:
    FileServer(const ms_scaff::etcd::SvcProvider::ptr &svc_provider,
               const std::shared_ptr<brpc::Server> &server,
               const FileRemoveMq::ptr &file_remove_mq);

    private:
    friend class FileServerBuilder;
    // 1.服务注册对象 (需要一直保存，对服务信息进行保活)
    ms_scaff::etcd::SvcProvider::ptr _svc_provider;
    // 2.brpc服务对象 (需要一直保存，对客户端请求进行处理)
    std::shared_ptr<brpc::Server> _server;
    // 3.文件删除消息队列 (需要一直保存，对文件删除消息进行处理)
    FileRemoveMq::ptr _file_remove_mq;
};

struct registry_settings {
    std::string reg_center_addr;
    std::string svc_name;
    std::string svc_addr;
};

class FileServerBuilder {
    public:
    FileServerBuilder();
    FileServerBuilder &withListenPort(unsigned int listen_port);
    FileServerBuilder &withMqUrl(const std::string &mq_url);
    FileServerBuilder &withRegistrySettings(const registry_settings &registry_settings);
    FileServerBuilder &withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings);
    FileServerBuilder &withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings);
    FileServerBuilder &withDeleteCacheDeclareSettings(const std::string &delete_cache_queue_info_jsonStr);
    FileServerBuilder &withFdfsSettings(const ms_scaff::fdfs::fdfs_settings &fdfs_settings);
    FileServerBuilder &withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr);
    FileServer::ptr build();

    private:
    unsigned int _listen_port;
    std::string _mq_url;
    registry_settings _registry_settings;
    ms_scaff::odb::mysql_settings _mysql_settings;
    ms_scaff::redis::redis_settings _redis_settings;
    ms_scaff::mq::declare_settings _delete_cache_declare_settings;
    ms_scaff::fdfs::fdfs_settings _fdfs_settings;
    ms_scaff::mq::declare_settings _del_file_declare_settings;
};

} // namespace svc_file
