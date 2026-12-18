#include "svc_server.h"

namespace svc_user {

UserServer::UserServer(std::shared_ptr<brpc::Server> &server, const ms_scaff::etcd::SvcProvider::ptr &registry) : _server(server), _registry(registry) {}
void UserServer::start() {
    _server->RunUntilAskedToQuit();
    // 退出前主动停止服务注册保活，避免退出过程中保活回调继续重新注册
    _registry->unregistry();
}

UserServer::ptr UserServerBuilder::build() {
    // 基于mq_url创建创建MQClient
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(_mq_url);
    // 基于mysql_settings & redis_settings & MQClient & 缓存删除队列配置创建SvcData对象
    auto svc_data = std::make_shared<SvcData>(_mysql_settings, _redis_settings, mq_client, _delete_cache_declare_settings);
    // 基于MQClient&del_file_declare_settings创建Publisher对象
    auto del_file_publisher = ms_scaff::mq::MQFactory::create<ms_scaff::mq::Publisher>(mq_client, _del_file_declare_settings);
    // 基于mail_settings初始化MailClient全局配置
    auto mail_client = std::make_shared<ms_scaff::mail::MailClient>(_mail_settings);
    // 基于SvcData&Publisher&MailClient创建UserService对象
    auto user_service_impl = new UserServiceImpl(svc_data, del_file_publisher, mail_client);
    // 基于registry_settings创建SvcProvider对象
    auto svc_provider = std::make_shared<ms_scaff::etcd::SvcProvider>(_registry_settings.reg_center_addr, _registry_settings.svc_name, _registry_settings.svc_addr);
    // 基于UserServiceImpl创建brpc::Server对象
    auto brpc_server = std::make_shared<brpc::Server>();
    int ret = brpc_server->AddService(user_service_impl, brpc::SERVER_OWNS_SERVICE); // 添加服务，把user_service_impl移交给brpc_server管理
    if (-1 == ret) {
        ERR("添加服务失败：user_service_impl");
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
    return std::make_shared<UserServer>(brpc_server, svc_provider);
}
UserServerBuilder &UserServerBuilder::withListenPort(unsigned int listen_port) {
    _listen_port = listen_port;
    return *this;
}
UserServerBuilder &UserServerBuilder::withMqUrl(const std::string &mq_url) {
    _mq_url = mq_url;
    return *this;
}
UserServerBuilder &UserServerBuilder::withRegistrySettings(const registry_settings &registry_settings) {
    _registry_settings = registry_settings;
    return *this;
}
UserServerBuilder &UserServerBuilder::withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings) {
    _mysql_settings = mysql_settings;
    return *this;
}
UserServerBuilder &UserServerBuilder::withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings) {
    _redis_settings = redis_settings;
    return *this;
}
UserServerBuilder &UserServerBuilder::withDeleteCacheDeclareSettings(const std::string &delete_cache_queue_info_jsonStr) {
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
UserServerBuilder &UserServerBuilder::withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr) {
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
UserServerBuilder &UserServerBuilder::withEmailSettings(const ms_scaff::mail::mail_settings &mail_settings) {
    _mail_settings = mail_settings;
    return *this;
}

} // namespace svc_user