#include <gflags/gflags.h>
#include "svc_server.h"

DEFINE_bool(async, false, "是否启用异步日志");
DEFINE_int32(level, 1, "日志输出等级: 1-debug;2-info;3-warn;4-error; 6-off");
DEFINE_string(format, "[%H:%M:%S][%-7l]: %v", "日志输出格式");
DEFINE_string(path, "stdout", "日志输出目标");

DEFINE_int32(listen_port, 9000, "服务监听端口");

DEFINE_string(reg_center_addr, "http://192.168.77.151:2379", "服务注册中心地址");

DEFINE_string(user_svc_name, "user", "用户服务名称");
DEFINE_string(file_svc_name, "file", "文件服务名称");
DEFINE_string(video_svc_name, "video", "视频服务名称");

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

int main(int argc, char *argv[]) {
    google::ParseCommandLineFlags(&argc, &argv, true);

    ms_scaff::log::log_settings log_settings = {
        .async = FLAGS_async,
        .level = FLAGS_level,
        .format = FLAGS_format,
        .path = FLAGS_path};
    ms_scaff::log::log_init(log_settings);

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
    svc_gateway::discovery_settings discovery_settings = {
        .reg_center_addr = FLAGS_reg_center_addr,
        .user_svc_name = FLAGS_user_svc_name,
        .file_svc_name = FLAGS_file_svc_name,
        .video_svc_name = FLAGS_video_svc_name};

    svc_gateway::GatewayServerBuilder builder;
    auto server = builder.withListenPort(static_cast<unsigned int>(FLAGS_listen_port))
                      .withMysqlSettings(mysql_settings)
                      .withRedisSettings(redis_settings)
                      .withDiscoverySettings(discovery_settings)
                      .build();
    server->start();
    return 0;
}
