#include <user_identify_role.h>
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
        // 5.1 新增用户身份角色关系
        // odb::transaction mtx(mql->begin());
        // auto rtx = redis->transaction(false, false);
        // vp_data::UserIdentifyRoleData tbl_uir(mtx, rtx, cache_sync);
        // tbl_uir.insert("user_id_1", vp_data::IdentifyType::ADMIN, vp_data::RoleType::ADMIN_NORMAL);
        // mtx.commit();
    }
    {
        // 5.2 获取用户身份角色关系
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserIdentifyRoleData tbl_uir(mtx, rtx, cache_sync);
        std::vector<vp_data::UserIdentifyRole> uirs = tbl_uir.list("user_id_1");
        for (const auto &uir : uirs) {
            std::cout << "user_id: " << uir.user_id() << ", identify_type: " << (int)uir.identify_type() << ", role_type: " << (int)uir.role_type() << std::endl;
        }
        mtx.commit();
    }
    {
        // 5.3 判断用户是否有指定身份角色
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserIdentifyRoleData tbl_uir(mtx, rtx, cache_sync);
        bool ret1 = tbl_uir.hasIdentify("user_id_1", vp_data::IdentifyType::NORMAL);
        bool ret2 = tbl_uir.hasIdentify("user_id_1", vp_data::IdentifyType::ADMIN);
        bool ret3 = tbl_uir.hasRole("user_id_1", vp_data::RoleType::ADMIN_NORMAL);
        bool ret4 = tbl_uir.hasRole("user_id_1", vp_data::RoleType::ADMIN_SUPER);
        bool ret5 = tbl_uir.hasRole("user_id_1", vp_data::RoleType::USER_NORNAL);
        bool ret6 = tbl_uir.hasRole("user_id_1", vp_data::RoleType::USER_GUEST);

        std::cout << ret1 << " " << ret2 << std::endl;                               // 1 1
        std::cout << ret3 << " " << ret4 << " " << ret5 << " " << ret6 << std::endl; // 1 0 1 0
        mtx.commit();
    }
    {
        // 5.4 删除用户身份角色关系
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserIdentifyRoleData tbl_uir(mtx, rtx, cache_sync);
        tbl_uir.remove("user_id_1", vp_data::IdentifyType::ADMIN, vp_data::RoleType::UNKNOWN);
        mtx.commit();
    }
    std::cout << "按回车退出" << std::endl;
    getchar();
    return 0;
}
