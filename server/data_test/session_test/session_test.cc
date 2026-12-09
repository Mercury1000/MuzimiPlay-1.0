#include <session.h>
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

    try {
        // 5. 实例化SessionData对象进行功能测试
        {
            // odb::transaction mtx(mql->begin());
            // auto rtx = redis->transaction(false, false);
            // vp_data::SessionData session_handler(mtx, rtx, cache_sync);
            // // 新增会话数据 (看看数据库中数据是否新增成功)
            // vp_data::Session session("session_id_2", "user_id_2");
            // session_handler.insert(session);
            // mtx.commit();
        }
        {
            // odb::transaction mtx(mql->begin());
            // auto rtx = redis->transaction(false, false);
            // vp_data::SessionData session_handler(mtx, rtx, cache_sync);
            // // 查询会话数据 (先看获取的数据是否正确,再看缓存中是否有数据)
            // auto session = session_handler.selectBySid("session_id_2");
            // if (session)
            // {
            //     std::cout << "session_id:" << session->session_id()
            //               << ",user_id:" << session->user_id().get() << std::endl;
            // }
            // mtx.commit();
        }
        {
            //   odb::transaction mtx(mql->begin());
            //   auto rtx = redis->transaction(false, false);
            //   vp_data::SessionData session_handler(mtx, rtx, cache_sync);
            //   auto session = session_handler.selectBySid("session_id_2");
            //   if (session) {
            //     session->set_user_id(odb::nullable<std::string>());
            //     session_handler.update(*session);
            //     DBG("等待3s后，查看是否收到延时删除信息");
            //   }
            // 更新会话数据
            // (设置会话用户ID，清空会话用户ID，看看缓存中数据是否被删除，以及是否会收到二次删除的消息)
            //   mtx.commit();
        }
        {
            // 删除会话数据 (通过会话ID删除)
            //   odb::transaction mtx(mql->begin());
            //   auto rtx = redis->transaction(false, false);
            //   vp_data::SessionData session_handler(mtx, rtx, cache_sync);
            //   session_handler.removeBySid("session_id_1");
            //   session_handler.removeBySid("session_id_2");
            //   mtx.commit();
        }
        {
            // 删除会话数据 (通过用户ID删除)
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::SessionData session_handler(mtx, rtx, cache_sync);
            auto ss1 = session_handler.selectBySid("session_id_1");
            auto ss2 = session_handler.selectBySid("session_id_2");
            session_handler.removeByUid("user_id_2");
            mtx.commit();
        }
    } catch (const vp_error::VpException &e) {
        std::cout << "vp error: " << e.what() << std::endl;
    } catch (const std::exception &e) {
        std::cout << "error: " << e.what() << std::endl;
    }

    std::cout << "回车退出程序" << std::endl;
    getchar();

    return 0;
}