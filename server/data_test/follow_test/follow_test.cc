#include <follow.h>
#include <microservice_scaffold/mq.h>

int main() {
    ms_scaff::log::log_init();
    // 1.实例化消息队列客户端对象
    const std::string url = "amqp://admin:123456@192.168.77.151:5672/";
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(url);
    // 2.实例化数据库操作对象
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};
    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    // 5. 测试功能
    {
        // odb::transaction mtx(mql->begin());
        // vp_data::FollowData follow_handler(mtx);
        // follow_handler.insert("user_1", "user_2");
        // follow_handler.insert("user_2", "user_1");
        // follow_handler.insert("user_1", "user_3");
        // mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        vp_data::FollowData follow_handler(mtx);
        std::cout << follow_handler.judge("user_1", "user_2") << std::endl;
        std::cout << follow_handler.judge("user_2", "user_1") << std::endl;
        std::cout << follow_handler.judge("user_1", "user_3") << std::endl;
        std::cout << follow_handler.judge("user_2", "user_3") << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        vp_data::FollowData follow_handler(mtx);
        follow_handler.remove("user_1", "user_2");
        follow_handler.remove("user_2", "user_1");
        follow_handler.remove("user_1", "user_3");
        mtx.commit();
    }

    return 0;
}