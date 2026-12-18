#include <gflags/gflags.h>
#include "svc_server.h"

DEFINE_bool(async, false, "是否启用异步日志");
DEFINE_int32(level, 1, "日志输出等级: 1-debug;2-info;3-warn;4-error; 6-off");
DEFINE_string(format, "[%H:%M:%S][%-7l]: %v", "日志输出格式");
DEFINE_string(path, "stdout", "日志输出目标");

DEFINE_int32(listen_port, 9003, "服务监听端口");
DEFINE_string(mq_url, "amqp://admin:123456@192.168.77.151:5672/", "消息队列地址");

DEFINE_string(reg_center_addr, "http://192.168.77.151:2379", "服务注册中心地址");
DEFINE_string(svc_name, "video", "服务名称");
DEFINE_string(svc_addr, "192.168.77.151:9003", "服务注册地址");

DEFINE_string(mysql_host, "192.168.77.151", "mysql服务器地址");
DEFINE_string(mysql_user, "root", "mysql用户名");
DEFINE_string(mysql_passwd, "123456", "mysql密码");
DEFINE_string(mysql_db, "vptest", "mysql数据库名称");
DEFINE_int32(mysql_port, 3306, "mysql服务器端口");
DEFINE_int32(mysql_pool, 3, "mysql连接池连接数");

DEFINE_string(redis_host, "192.168.77.151", "redis服务器地址");
DEFINE_int32(redis_port, 6379, "redis服务器端口");
DEFINE_string(redis_user, "default", "redis用户名");
DEFINE_string(redis_passwd, "123456", "redis密码");
DEFINE_int32(redis_db, 0, "redis数据库编号");
DEFINE_int32(redis_pool, 3, "redis连接池连接数");

DEFINE_string(elastic_url, "http://elastic:123456@192.168.77.151:9200/", "elasticsearch服务器地址");

DEFINE_string(delete_cache_queue_info,
              R"({"exchange":"delete_cache_exchange",
                "type":"delayed","queue":"delete_cache_queue",
                "binding_key":"delete_cache_key",
                "delayed_ttl":3000})",
              "Json格式的缓存删除消息队列信息");

DEFINE_string(cache_to_db_queue_info,
              R"({"exchange":"cache_sync_to_db_exchange",
                "type":"delayed","queue":"cache_sync_to_db_queue",
                "binding_key":"cache_sync_to_db_key",
                "delayed_ttl":300000})",
              "Json格式的缓存同步数据库消息队列信息");

DEFINE_string(delete_file_queue_info,
              R"({"exchange":"delete_file_exchange",
                "type":"direct","queue":"delete_file_queue",
                "binding_key":"delete_file_key",
                "delayed_ttl":0})",
              "Json格式的文件删除消息队列信息");

DEFINE_string(video_transcode_queue_info,
              R"({"exchange":"video_transcode_exchange",
                "type":"direct","queue":"video_transcode_queue",
                "binding_key":"video_transcode_key",
                "delayed_ttl":0})",
              "Json格式的视频转码消息队列信息");

int main(int argc, char *argv[]) {
    google::ParseCommandLineFlags(&argc, &argv, true);

    ms_scaff::log::log_settings log_settings = {
        .async = FLAGS_async,
        .level = FLAGS_level,
        .format = FLAGS_format,
        .path = FLAGS_path};

    ms_scaff::log::log_init(log_settings);
    unsigned int listen_port = FLAGS_listen_port;
    std::string mq_url = FLAGS_mq_url;

    svc_video::registry_settings registry_settings = {
        .reg_center_addr = FLAGS_reg_center_addr,
        .svc_name = FLAGS_svc_name,
        .svc_addr = FLAGS_svc_addr};
    ms_scaff::odb::mysql_settings mysql_settings = {
        .host = FLAGS_mysql_host,
        .user = FLAGS_mysql_user,
        .passwd = FLAGS_mysql_passwd,
        .db = FLAGS_mysql_db,
        .port = static_cast<unsigned int>(FLAGS_mysql_port),
        .connection_pool_size = static_cast<unsigned int>(FLAGS_mysql_pool)};
    ms_scaff::redis::redis_settings redis_settings = {
        .db = FLAGS_redis_db,
        .port = FLAGS_redis_port,
        .host = FLAGS_redis_host,
        .user = FLAGS_redis_user,
        .passwd = FLAGS_redis_passwd,
        .connection_pool_size = static_cast<size_t>(FLAGS_redis_pool)};

    svc_video::VideoServerBuilder builder;
    auto server = builder.withListenPort(listen_port)
                      .withMqUrl(mq_url)
                      .withElasticUrl(FLAGS_elastic_url)
                      .withRegistrySettings(registry_settings)
                      .withMysqlSettings(mysql_settings)
                      .withRedisSettings(redis_settings)
                      .withDeleteCacheDeclareSettings(FLAGS_delete_cache_queue_info)
                      .withCacheToDBDeclareSettings(FLAGS_cache_to_db_queue_info)
                      .withDelFileDeclareSettings(FLAGS_delete_file_queue_info)
                      .withVideoTranscodeDeclareSettings(FLAGS_video_transcode_queue_info)
                      .build();
    server->start();
    return 0;
}
