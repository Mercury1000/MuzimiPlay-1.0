#include <permission_role.h>
#include <svc_user/source/svc_sync.h>

int main() {
    ms_scaff::log::log_init();
    // 1.实例化消息队列客户端对象
    const std::string url = "amqp://admin:123456@192.168.77.151:5672/";
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(url);
    // 2.实例化数据库操作对象
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};

    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    // 3. 实例化缓存操作对象
    ms_scaff::redis::redis_settings redis_settings = {.host = "192.168.77.151", .passwd = "123456", .connection_pool_size = 5};
    auto redis = ms_scaff::redis::RedisFactory::create(redis_settings);
    // 4. 实例化缓存同步操作对象
    ms_scaff::mq::declare_settings dsettings = {.exchange_type = ms_scaff::mq::DELAYED, .exchange = "delete_cache_exchange", .queue = "delete_cache_queue", .binding_key = "delete_cache_key", .delayed_ttl = 3000};
    auto cache_sync = std::make_shared<svc_user::CacheDelete>(mq_client, *redis, dsettings);
    // 5. 测试功能
    {
        // // 5.1 新增权限角色关系
        // odb::transaction mtx(mql->begin());
        // auto rtx = redis->transaction(false, false);
        // vp_data::PermissionRoleData tbl_uir(mtx, rtx, cache_sync);
        // tbl_uir.insert("/HttpService/getCode", vp_data::RoleType::UNKNOWN);
        // tbl_uir.insert("/HttpService/tempLogin", vp_data::RoleType::USER_GUEST);
        // std::vector<vp_data::RoleType> roles = {
        //     vp_data::RoleType::ADMIN_SUPER,
        //     vp_data::RoleType::ADMIN_NORMAL,
        //     vp_data::RoleType::USER_NORNAL,
        // };
        // tbl_uir.insert("/HttpService/logout", roles);
        // mtx.commit();
    }
    {
        // 5.2 获取权限角色关系
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::PermissionRoleData tbl_uir(mtx, rtx, cache_sync);
        std::unordered_set<vp_data::RoleType> roles = tbl_uir.list("/HttpService/getCode");
        std::cout << "getCode roles:" << std::endl;
        for (auto role : roles) {
            std::cout << (int)role << std::endl;
        }
        roles = tbl_uir.list("/HttpService/tempLogin");
        std::cout << "tempLogin roles:" << std::endl;
        for (auto role : roles) {
            std::cout << (int)role << std::endl;
        }
        roles = tbl_uir.list("/HttpService/logout");
        std::cout << "logout roles:" << std::endl;
        for (auto role : roles) {
            std::cout << (int)role << std::endl;
        }
        mtx.commit();
    }
    {
        // 5.3 删除权限角色关系
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::PermissionRoleData tbl_uir(mtx, rtx, cache_sync);
        // tbl_uir.remove("/HttpService/logout", vp_data::RoleType::ADMIN_SUPER);
        tbl_uir.remove("/HttpService/logout");
        mtx.commit();
    }
    std::cout << "按回车退出" << std::endl;
    getchar();
    return 0;
}