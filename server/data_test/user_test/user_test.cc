#include <user.h>
#include <common/error.h>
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

    // 5. 功能测试
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            bool ret = tbl_ud.isExist("mercury@qq.com");
            if (!ret) {
                tbl_ud.insert("user_id_10", "mercury@qq.com");
            } else {
                std::cout << "mercury@qq.com 已注册" << std::endl;
            }
            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            tbl_ud.updatePasswd("user_id_10", "123456");
            tbl_ud.updateNickname("user_id_10", "Muzimi");
            tbl_ud.updateAvatar("user_id_10", "avatar_fid_10");
            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            std::cout << tbl_ud.verify("mercury@qq.com", "123456") << std::endl;
            std::cout << tbl_ud.verify("mercury", "123456") << std::endl;
            std::cout << tbl_ud.verify("mercury", "12345678") << std::endl;
            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            // auto user = tbl_ud.getUser("user_id_1");
            std::unordered_set<std::string> user_ids = {
                "user_id_1",
                "user_id_2",
                "user_id_3"};
            std::vector<vp_data::User::ptr> users = tbl_ud.getListById(user_ids);
            for (const auto &user : users) {
                if (user) {
                    std::cout << user->user_id() << std::endl;
                    std::cout << user->email() << std::endl;
                    std::cout << user->nickname() << std::endl;
                    if (user->avatar())
                        std::cout << user->avatar().get() << std::endl;
                    std::cout << boost::posix_time::to_simple_string(user->reg_time()) << std::endl;
                } else {
                    std::cout << "未获取到用户信息 " << std::endl;
                }

                std::cout << "----------------------------------" << std::endl;
            }

            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            tbl_ud.updateStatus("user_id_8", vp_data::UserStatus::DISABLE);

            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);

            auto users = tbl_ud.getIdentifyUserList(vp_data::UserStatus::ENABLE, vp_data::IdentifyType::ADMIN, 1, 3);
            std::cout << "管理员列表:\ntotal: " << users->total << std::endl;
            for (const auto &user : users->users) {
                if (user.user) {
                    std::cout << user.user->user_id() << std::endl;
                    std::cout << user.user->email() << std::endl;
                    std::cout << user.user->nickname() << std::endl;
                    if (user.user->avatar())
                        std::cout << user.user->avatar().get() << std::endl;
                    std::cout << boost::posix_time::to_simple_string(user.user->reg_time()) << std::endl;
                } else {
                    std::cout << "未获取到用户信息 " << std::endl;
                }

                std::cout << "----------------------------------" << std::endl;
            }

            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);

            std::cout << "UserStatus: " << std::endl;
            std::cout << tbl_ud.isEnable("user_id_1") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_2") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_3") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_4") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_5") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_6") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_7") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_8") << std::endl;
            std::cout << tbl_ud.isEnable("user_id_9") << std::endl;

            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::UserData tbl_ud(mtx, rtx, cache_sync);
            tbl_ud.updateAdmin("user_id_2", "张三父亲", "我是李四", vp_data::UserStatus::ENABLE);
            mtx.commit();
        } catch (vp_error::VpException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    return 0;
}
