#pragma once
#include "svc_rpc.h"

namespace svc_gateway {
class GatewayServer {
    public:
    using ptr = std::shared_ptr<GatewayServer>;
    GatewayServer(std::shared_ptr<brpc::Server> &server);
    void start();

    private:
    std::shared_ptr<brpc::Server> _server;
};

struct discovery_settings {
    std::string reg_center_addr;
    std::string user_svc_name;
    std::string file_svc_name;
    std::string video_svc_name;
};

class GatewayServerBuilder {
    public:
    GatewayServerBuilder() = default;
    ~GatewayServerBuilder() = default;
    GatewayServer::ptr build();
    GatewayServerBuilder &withListenPort(unsigned int listen_port);
    GatewayServerBuilder &withMysqlSettings(const ms_scaff::odb::mysql_settings &mysql_settings);
    GatewayServerBuilder &withRedisSettings(const ms_scaff::redis::redis_settings &redis_settings);
    GatewayServerBuilder &withDiscoverySettings(const discovery_settings &discovery_settings);

    private:
    unsigned int _listen_port;
    ms_scaff::odb::mysql_settings _mysql_settings;
    ms_scaff::redis::redis_settings _redis_settings;
    discovery_settings _discovery_settings;
};

} // namespace svc_gateway