#include "svc_server.h"

namespace svc_video {

VideoServer::VideoServer(std::shared_ptr<brpc::Server> &server, const ms_scaff::etcd::SvcProvider::ptr &registry) : _server(server), _registry(registry) {}
void VideoServer::start() {
    _server->RunUntilAskedToQuit();
    // 退出前主动停止服务注册保活，避免退出过程中保活回调继续重新注册
    _registry->unregistry();
}

VideoServer::ptr VideoServerBuilder::build() {
    // 基于mq_url创建创建MQClient
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(_mq_url);
    // 基于elastic_url创建创建ESClient
    std::vector<std::string> hosts = {_elastic_url};
    auto elastic_client = std::make_shared<ms_scaff::elastic::ESClient>(hosts);
    vp_data::VideoSearchData::init(elastic_client);
    // 基于文件删除队列配置创建文件删除消息发布者
    auto del_file_publisher = ms_scaff::mq::MQFactory::create<ms_scaff::mq::Publisher>(mq_client, _del_file_declare_settings);
    // 基于视频转码消息发布者配置创建视频转码消息发布者
    auto transcode_publisher = ms_scaff::mq::MQFactory::create<ms_scaff::mq::Publisher>(mq_client, _video_transcode_declare_settings);
    // 基于mysql_settings & redis_settings &ESClient & MQClient
    // 缓存删除队列配置& 缓存同步数据库配置
    // 文件删除消息发布者& 视频转码消息发布者 创建SvcData对象
    auto svc_data = std::make_shared<SvcData>(_mysql_settings, _redis_settings, elastic_client, mq_client,
                                              _delete_cache_declare_settings, _cache_to_db_declare_settings, del_file_publisher, transcode_publisher);
    // 基于SvcData&Publisher创建VideoService对象
    auto video_service_impl = new VideoServiceImpl(svc_data);
    // 基于registry_settings创建SvcProvider对象
    auto svc_provider = std::make_shared<ms_scaff::etcd::SvcProvider>(_registry_settings.reg_center_addr, _registry_settings.svc_name, _registry_settings.svc_addr);
    // 基于VideoServiceImpl创建brpc::Server对象
    auto brpc_server = std::make_shared<brpc::Server>();
    int ret = brpc_server->AddService(video_service_impl, brpc::SERVER_OWNS_SERVICE); // 添加服务，把video_service_impl移交给brpc_server管理
    if (-1 == ret) {
        ERR("添加服务失败：video_service_impl");
        abort();
    }
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;
    options.num_threads = 9;                          // 与bthread_concurrency默认值保持一致，避免并发数调小告警
    ret = brpc_server->Start(_listen_port, &options); // 启动brpc_server，监听端口为_listen_port
    if (-1 == ret) {
        ERR("启动brpc_server失败,端口:{}", _listen_port);
        abort();
    }
    // 注册服务
    svc_provider->registry();
    return std::make_shared<VideoServer>(brpc_server, svc_provider);
}
VideoServerBuilder &VideoServerBuilder::withListenPort(unsigned int listen_port) {
    _listen_port = listen_port;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withMqUrl(const std::string &mq_url) {
    _mq_url = mq_url;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withElasticUrl(const std::string &elastic_url) {
    _elastic_url = elastic_url;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withRegistrySettings(const registry_settings &registry_settings) {
    _registry_settings = registry_settings;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings) {
    _mysql_settings = mysql_settings;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings) {
    _redis_settings = redis_settings;
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withDeleteCacheDeclareSettings(const std::string &delete_queue_info_jsonStr) {
    auto delete_queue_info = ms_scaff::util::JSON::deserialize(delete_queue_info_jsonStr);
    if (!delete_queue_info || !delete_queue_info->isObject()) {
        ERR("delete_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *delete_queue_info;
    _delete_cache_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withCacheToDBDeclareSettings(const std::string &cache_to_db_queue_info_jsonStr) {
    auto cache_to_db_queue_info = ms_scaff::util::JSON::deserialize(cache_to_db_queue_info_jsonStr);
    if (!cache_to_db_queue_info || !cache_to_db_queue_info->isObject()) {
        ERR("cache_to_db_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *cache_to_db_queue_info;
    _cache_to_db_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}
VideoServerBuilder &VideoServerBuilder::withDelFileDeclareSettings(const std::string &del_file_queue_info_jsonStr) {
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

VideoServerBuilder &VideoServerBuilder::withVideoTranscodeDeclareSettings(const std::string &video_transcode_queue_info_jsonStr) {
    auto video_transcode_queue_info = ms_scaff::util::JSON::deserialize(video_transcode_queue_info_jsonStr);
    if (!video_transcode_queue_info || !video_transcode_queue_info->isObject()) {
        ERR("video_transcode_queue_info 格式错误");
        abort();
    }
    const Json::Value &queue_info = *video_transcode_queue_info;
    _video_transcode_declare_settings = {
        .exchange_type = queue_info["type"].asString(),
        .exchange = queue_info["exchange"].asString(),
        .queue = queue_info["queue"].asString(),
        .binding_key = queue_info["binding_key"].asString(),
        .delayed_ttl = queue_info["delayed_ttl"].asInt(),
    };
    return *this;
}

} // namespace svc_video
