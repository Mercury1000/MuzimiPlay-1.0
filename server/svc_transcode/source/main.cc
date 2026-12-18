#include "svc_server.h"
#include <gflags/gflags.h>
#include <microservice_scaffold/util.h>

DEFINE_bool(async, false, "是否启用异步日志");
DEFINE_int32(level, 1, "日志输出等级: 1-debug;2-info;3-warn;4-error; 6-off");
DEFINE_string(format, "[%H:%M:%S][%-7l]: %v", "日志输出格式");
DEFINE_string(path, "stdout", "日志输出目标");

DEFINE_string(mq_url, "amqp://admin:123456@192.168.77.151:5672/", "消息队列地址");

DEFINE_string(mysql_host, "192.168.77.151", "mysql服务器地址");
DEFINE_string(mysql_user, "root", "mysql用户名");
DEFINE_string(mysql_passwd, "123456", "mysql密码");
DEFINE_string(mysql_db, "vptest", "mysql数据库名称");
DEFINE_int32(mysql_port, 3306, "mysql服务器端口");
DEFINE_int32(mysql_pool, 3, "mysql连接池连接数");

DEFINE_string(fdfs_trackers, "192.168.77.151:22122", "fastdfs tracker服务器地址，多个以逗号分隔");
DEFINE_int32(fdfs_connect_timeout, 30, "fastdfs连接超时时间(秒)");
DEFINE_int32(fdfs_network_timeout, 30, "fastdfs网络超时时间(秒)");
DEFINE_bool(fdfs_use_pool, true, "是否启用fastdfs连接池");
DEFINE_int32(fdfs_pool_max_idle, 3600, "fastdfs连接池连接最大空闲时间(秒)");

DEFINE_string(access_url, "/HttpService/downloadVideo?fileId=", "视频文件下载路径"); // mpv客户端会把访问m3u8文件的url拼接在前面
DEFINE_string(temp_path, "./temp", "转码临时文件目录");

DEFINE_int32(hls_time, 10, "hls分片时长(秒)");
DEFINE_string(hls_playlist_type, "vod", "hls播放类型: vod/event");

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

    ms_scaff::odb::mysql_settings mysql_settings = {
        .host = FLAGS_mysql_host,
        .user = FLAGS_mysql_user,
        .passwd = FLAGS_mysql_passwd,
        .db = FLAGS_mysql_db,
        .port = static_cast<unsigned int>(FLAGS_mysql_port),
        .connection_pool_size = static_cast<unsigned int>(FLAGS_mysql_pool)};

    std::vector<std::string> fdfs_trackers;
    ms_scaff::util::STR::split(FLAGS_fdfs_trackers, ",", fdfs_trackers);
    ms_scaff::fdfs::fdfs_settings fdfs_settings = {
        .trackers = fdfs_trackers,
        .connect_timeout = FLAGS_fdfs_connect_timeout,
        .network_timeout = FLAGS_fdfs_network_timeout,
        .use_connection_pool = FLAGS_fdfs_use_pool,
        .connection_pool_max_idle_time = FLAGS_fdfs_pool_max_idle};

    ms_scaff::hls::hls_settings hls_settings = {
        .hls_time = static_cast<size_t>(FLAGS_hls_time),
        .playlist_type = FLAGS_hls_playlist_type};

    svc_transcode::TranscodeServerBuilder builder;
    auto server = builder.withMqUrl(FLAGS_mq_url)
                      .withBaseUrl(FLAGS_access_url)
                      .withTempPath(FLAGS_temp_path)
                      .withMysqlSettings(mysql_settings)
                      .withFdfsSettings(fdfs_settings)
                      .withMqDeclareSettings(FLAGS_video_transcode_queue_info)
                      .withHlsSettings(hls_settings)
                      .build();
    server->wait();
    return 0;
}
