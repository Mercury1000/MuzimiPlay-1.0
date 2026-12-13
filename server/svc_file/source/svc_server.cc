#include "svc_server.h"

namespace svc_file {

/*FileServer ------------------------------------*/
FileServer::FileServer(const ms_scaff::etcd::SvcProvider::ptr &svc_provider,
                       const std::shared_ptr<brpc::Server> &server,
                       const FileRemoveMq::ptr &file_remove_mq) : _svc_provider(svc_provider),
                                                                  _server(server),
                                                                  _file_remove_mq(file_remove_mq) {}

void FileServer::start() {
    _server->RunUntilAskedToQuit();
    // 退出前主动停止服务注册保活，避免退出过程中保活回调继续重新注册
    _svc_provider->unregistry();
}
/*FileServer ------------------------------------*/

/*FileServerBuilder -----------------------------*/
FileServerBuilder::FileServerBuilder() = default;
FileServer::~FileServer() = default;

FileServerBuilder &FileServerBuilder::withRegistrySettings(const registry_settings &registry_settings) {
    _registry_settings = registry_settings;
    return *this;
}
FileServerBuilder &FileServerBuilder::withListenPort(unsigned int listen_port) {
    _listen_port = listen_port;
    return *this;
}
FileServerBuilder &FileServerBuilder::withMqUrl(const std::string &mq_url) {
    _mq_url = mq_url;
    return *this;
}
FileServerBuilder &FileServerBuilder::withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings) {
    _mysql_settings = mysql_settings;
    return *this;
}
FileServerBuilder &FileServerBuilder::withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings) {
    _redis_settings = redis_settings;
    return *this;
}
FileServerBuilder &FileServerBuilder::withDeleteCacheDeclareSettings(const std::string &delete_cache_queue_info_jsonStr) {
    auto delete_cache_queue_info = ms_scaff::util::JSON::deserialize(delete_cache_queue_info_jsonStr);
    if (!delete_cache_queue_info || !delete_cache_queue_info->isObject()) {
        ERR("delete_cache_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *delete_cache_queue_info;
    _delete_cache_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}
FileServerBuilder &FileServerBuilder::withFdfsSettings(const ms_scaff::fdfs::fdfs_settings &fdfs_settings) {
    _fdfs_settings = fdfs_settings;
    return *this;
}
FileServerBuilder &FileServerBuilder::withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr) {
    auto del_file_queue_info = ms_scaff::util::JSON::deserialize(del_file_queue_info_jsonStr);
    if (!del_file_queue_info || !del_file_queue_info->isObject()) {
        ERR("del_file_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *del_file_queue_info;
    _del_file_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}

FileServer::ptr FileServerBuilder::build() {
    // 1.基于mq_url创建创建MQClient
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(_mq_url);
    // 2.基于mysql_settings & redis_settings & MQClient & 缓存删除队列配置创建SvcData对象
    auto svc_data = std::make_shared<SvcData>(_mysql_settings, _redis_settings, mq_client, _delete_cache_declare_settings);
    // 3.基于fdfs_settings初始化FdfsClient全局配置
    ms_scaff::fdfs::FDFSClient::init(_fdfs_settings);
    // 4.基于SvcData 和 mq_settings创建FileRemoveMq对象
    auto file_remove_mq = std::make_shared<FileRemoveMq>(svc_data, mq_client, _del_file_declare_settings);
    // 5.基于registry_settings创建SvcProvider对象
    auto svc_provider = std::make_shared<ms_scaff::etcd::SvcProvider>(_registry_settings.reg_center_addr, _registry_settings.svc_name, _registry_settings.svc_addr);
    // 6.基于SvcData创建FileSeviceImpl对象
    auto file_service_impl = new FileServiceImpl(svc_data);
    // 7.基于FileSeviceImpl创建brpc::Server对象
    auto brpc_server = std::make_shared<brpc::Server>();
    int ret = brpc_server->AddService(file_service_impl, brpc::SERVER_OWNS_SERVICE); // 添加服务，把file_service_impl移交给brpc_server管理
    if (-1 == ret) {
        ERR("添加服务失败：file_service_impl");
        abort();
    }
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;
    options.num_threads = 9; // 与bthread_concurrency默认值保持一致，避免并发数调小告警
    ret = brpc_server->Start(_listen_port, &options); // 启动brpc_server，监听端口为_listen_port
    if (-1 == ret) {
        ERR("启动brpc_server失败,端口:{}", _listen_port);
        abort();
    }
    // 注册服务
    svc_provider->registry();
    // 8.基于SvcProvider&brpc::Server&FileRemoveMq创建FileServer对象
    return FileServer::ptr(new FileServer(svc_provider, brpc_server, file_remove_mq));
}

/*FileServerBuilder -----------------------------*/

} // namespace svc_file