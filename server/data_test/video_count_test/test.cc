#include <video_count.h>
#include <common/error.h>
#include <iostream>
#include <svc_video/source/svc_sync.h>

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
    ms_scaff::mq::declare_settings del_cache_settings = {.exchange_type = ms_scaff::mq::DELAYED, .exchange = "delete_cache_exchange", .queue = "delete_cache_queue", .binding_key = "delete_cache_key", .delayed_ttl = 3000};
    auto delete_cache = std::make_shared<svc_video::CacheDelete>(mq_client, *redis, del_cache_settings);

    ms_scaff::mq::declare_settings sync_cache_settings = {.exchange_type = ms_scaff::mq::DELAYED, .exchange = "cache_sync_to_db_exchange", .queue = "cache_sync_to_db_queue", .binding_key = "cache_sync_to_db_key", .delayed_ttl = 30000};
    auto cache_sync = std::make_shared<svc_video::CacheToDB>(mql, redis, delete_cache, mq_client, sync_cache_settings);

    // 6. 更新播放量
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::VideoCountData vcd(mtx, rtx, cache_sync);
            vcd.updateVideoPlayCount("video_1", 1);
            vcd.updateVideoPlayCount("video_1", 1);
            mtx.commit();
            std::cout << "更新播放量成功" << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    // 6. 获取播放量
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::VideoCountData vcd(mtx, rtx, cache_sync);
            auto play_count = vcd.getCount("video_1");
            std::cout << "播放量: " << play_count->play_count << std::endl; //  15 -> 17
            std::cout << "点赞量: " << play_count->like_count << std::endl; // 4
            mtx.commit();
            std::cout << "获取播放量成功" << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    // 7. 更新点赞量
    std::cout << "按回车点赞量+1,播放量-2" << std::endl;
    getchar();
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::VideoCountData vcd(mtx, rtx, cache_sync);
            vcd.updateVideoLikeCount("video_1", 1); // 4 -> 5
            vcd.updateVideoPlayCount("video_1", -1);
            vcd.updateVideoPlayCount("video_1", -1); // 17 -> 15
            mtx.commit();
            std::cout << "更新点赞量成功" << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }

    // 6. 获取播放量
    {
        try {
            odb::transaction mtx(mql->begin());
            auto rtx = redis->transaction(false, false);
            vp_data::VideoCountData vcd(mtx, rtx, cache_sync);
            auto play_count = vcd.getCount("video_1");
            std::cout << "播放量: " << play_count->play_count << std::endl; // 12
            std::cout << "点赞量: " << play_count->like_count << std::endl;
            mtx.commit();
            std::cout << "获取播放量成功" << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    getchar();
    return 0;
}
