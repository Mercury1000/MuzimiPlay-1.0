#include <videoid_list.h>
#include <common/error.h>
#include <iostream>
#include <svc_video/source/svc_sync.h>

int main() {
    ms_scaff::log::log_init();
    const std::string url = "amqp://admin:123456@192.168.77.151:5672/";
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(url);
    // 2.实例化数据库操作对象
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};
    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    // 3. 实例化缓存操作对象
    ms_scaff::redis::redis_settings redis_settings = {.host = "192.168.77.151", .passwd = "123456", .connection_pool_size = 5};
    auto redis = ms_scaff::redis::RedisFactory::create(redis_settings);
    // // 4. 实例化缓存同步操作对象
    ms_scaff::mq::declare_settings dsettings = {.exchange_type = ms_scaff::mq::DELAYED, .exchange = "delete_cache_exchange", .queue = "delete_cache_queue", .binding_key = "delete_cache_key", .delayed_ttl = 3000};
    auto cache_sync = std::make_shared<svc_video::CacheDelete>(mq_client, *redis, dsettings);

    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        auto list = vild.getMainPageList(0, 10);
        std::cout << "首页视频列表:" << std::endl;
        for (auto &item : list) {
            std::cout << item << std::endl;
        }
        std::cout << "------------------" << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        auto list = vild.getUserPageList("user_id_1", 0, 10);
        std::cout << "用户视频列表:" << std::endl;
        for (auto &item : list) {
            std::cout << item << std::endl;
        }
        std::cout << "------------------" << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        auto list = vild.getCategoryPageList(1, 0, 10);
        std::cout << "分类视频列表:" << std::endl;
        for (auto &item : list) {
            std::cout << item << std::endl;
        }
        std::cout << "------------------" << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        auto list = vild.getTagPageList(3, 0, 10);
        std::cout << "标签视频列表:" << std::endl;
        for (auto &item : list) {
            std::cout << item << std::endl;
        }
        std::cout << "------------------" << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        auto list = vild.getStatusVideoList(vp_data::VideoStatus::OFFLINE, 0, 10);
        std::cout << "状态视频列表:" << std::endl;
        std::cout << "总视频数:" << list->total << std::endl;
        for (auto &item : list->videos) {
            std::cout << item->video_id() << std::endl;
        }
        std::cout << "------------------" << std::endl;
        mtx.commit();
    }
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoIDListData vild(mtx, rtx, cache_sync);
        vild.syncPageListCache("video_6", "user_id_3", 2, {1, 2});
        mtx.commit();
    }
    getchar();
    return 0;
}
