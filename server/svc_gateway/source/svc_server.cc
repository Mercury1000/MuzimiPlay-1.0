#include "svc_server.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <thread>
#include <unistd.h>

namespace svc_gateway {

namespace {
volatile std::sig_atomic_t g_quit = 0;
void quit_handler(int) {
    g_quit = 1;
}
} // namespace

GatewayServer::GatewayServer(std::shared_ptr<brpc::Server> &server)
    : _server(server) {}

void GatewayServer::start() {
    std::signal(SIGINT, quit_handler);
    std::signal(SIGTERM, quit_handler);
    while (!g_quit) {
        usleep(100 * 1000);
    }
    _server->Stop(0);
    // 等待进行中的请求完成，超时后强制退出，避免客户端连接卡住导致进程无法退出
    std::atomic<bool> joined{false};
    std::thread join_thread([this, &joined]() {
        _server->Join();
        joined.store(true);
    });
    for (int i = 0; i < 30 && !joined.load(); ++i) {
        usleep(100 * 1000);
    }
    if (!joined.load()) {
        WRN("等待进行中请求完成超时，强制退出");
        std::_Exit(0);
    }
    join_thread.join();
}

GatewayServer::ptr GatewayServerBuilder::build() {
    // 1. 基于mysql_settings & redis_settings创建SvcData对象
    auto svc_data = std::make_shared<SvcData>(_mysql_settings, _redis_settings);
    // 2. 创建服务信道管理对象，并设置需要监控的子服务
    auto svc_channels = std::make_shared<ms_scaff::rpc::SvcChannels>();
    svc_channels->SetWatch(_discovery_settings.user_svc_name);
    svc_channels->SetWatch(_discovery_settings.file_svc_name);
    svc_channels->SetWatch(_discovery_settings.video_svc_name);
    // 3. 创建服务发现对象，子服务上下线时更新信道
    auto online_cb = std::bind(&ms_scaff::rpc::SvcChannels::addNode, svc_channels.get(), std::placeholders::_1, std::placeholders::_2);
    auto offline_cb = std::bind(&ms_scaff::rpc::SvcChannels::delNode, svc_channels.get(), std::placeholders::_1, std::placeholders::_2);
    auto watcher = std::make_shared<ms_scaff::etcd::SvcWatcher>(_discovery_settings.reg_center_addr, online_cb, offline_cb);
    watcher->watch();
    // 4. 基于SvcData、信道管理对象、服务发现对象创建HttpService对象
    auto http_service_impl = new HttpServiceImpl(_discovery_settings.user_svc_name,
                                                 _discovery_settings.file_svc_name,
                                                 _discovery_settings.video_svc_name,
                                                 watcher, svc_channels, svc_data);
    // 6. 基于HttpServiceImpl创建brpc::Server对象
    auto brpc_server = std::make_shared<brpc::Server>();
    int ret = brpc_server->AddService(http_service_impl, brpc::SERVER_OWNS_SERVICE); // 添加服务，把http_service_impl移交给brpc_server管理
    if (-1 == ret) {
        ERR("添加服务失败：http_service_impl");
        abort();
    }
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;
    options.num_threads = 9;
    ret = brpc_server->Start(_listen_port, &options);
    if (-1 == ret) {
        ERR("启动brpc_server失败,端口:{}", _listen_port);
        abort();
    }
    // 7. 注册服务
    return std::make_shared<GatewayServer>(brpc_server);
}

GatewayServerBuilder &GatewayServerBuilder::withListenPort(unsigned int listen_port) {
    _listen_port = listen_port;
    return *this;
}
GatewayServerBuilder &GatewayServerBuilder::withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings) {
    _mysql_settings = mysql_settings;
    return *this;
}
GatewayServerBuilder &GatewayServerBuilder::withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings) {
    _redis_settings = redis_settings;
    return *this;
}
GatewayServerBuilder &GatewayServerBuilder::withDiscoverySettings(const discovery_settings &discovery_settings) {
    _discovery_settings = discovery_settings;
    return *this;
}

} // namespace svc_gateway
