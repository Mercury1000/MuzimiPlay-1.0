#include <user_statistic.h>
#include <iostream>
#include <unordered_map>

int main() {
    ms_scaff::log::log_init();
    // 1.实例化数据库操作对象
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};

    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    // 2. 实例化缓存操作对象
    ms_scaff::redis::redis_settings redis_settings = {.host = "192.168.77.151", .passwd = "123456", .connection_pool_size = 5};
    auto redis = ms_scaff::redis::RedisFactory::create(redis_settings);

    const std::string uid = "user_id_1";
    const std::string cache_key = "user_statistic_" + uid;

    // 3. 功能测试
    {
        // 3.1 获取用户统计信息：清空缓存，走数据库查询
        redis->del(cache_key);
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserStatisticData us_data(mtx, rtx);
        auto us = us_data.getStatistic(uid);
        std::cout << "[from db] follow_count: " << us->follow_count
                  << ", follower_count: " << us->follower_count
                  << ", video_play_count: " << us->video_play_count
                  << ", video_like_count: " << us->video_like_count << std::endl;
        mtx.commit();
    }
    {
        // 3.2 获取用户统计信息：预先写入缓存，走缓存查询
        std::unordered_map<std::string, std::string> cache_data = {
            {"playCount", "100"},
            {"likeCount", "200"},
            {"followedCount", "300"},
            {"followerCount", "400"}};
        redis->hset(cache_key, cache_data.begin(), cache_data.end());
        redis->expire(cache_key, 1800);

        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserStatisticData us_data(mtx, rtx);
        auto us = us_data.getStatistic(uid);
        std::cout << "[from cache] follow_count: " << us->follow_count
                  << ", follower_count: " << us->follower_count
                  << ", video_play_count: " << us->video_play_count
                  << ", video_like_count: " << us->video_like_count << std::endl;
        mtx.commit();
    }
    {
        // 3.3 更新缓存中的各项统计计数
        odb::transaction mtx(mql->begin());
        {
            auto rtx = redis->transaction(false, false);
            vp_data::UserStatisticData us_data(mtx, rtx);
            us_data.updatePlayCount(uid, 1);
        }
        {
            auto rtx = redis->transaction(false, false);
            vp_data::UserStatisticData us_data(mtx, rtx);
            us_data.updateLikeCount(uid, 2);
        }
        {
            auto rtx = redis->transaction(false, false);
            vp_data::UserStatisticData us_data(mtx, rtx);
            us_data.updateFollowedCount(uid, 3);
        }
        {
            auto rtx = redis->transaction(false, false);
            vp_data::UserStatisticData us_data(mtx, rtx);
            us_data.updateFollowerCount(uid, 4);
        }
        mtx.commit();
    }
    {
        // 3.4 校验更新结果：更新后应分别为 101 / 202 / 303 / 404
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::UserStatisticData us_data(mtx, rtx);
        auto us = us_data.getStatistic(uid);
        std::cout << "[after update] follow_count: " << us->follow_count
                  << ", follower_count: " << us->follower_count
                  << ", video_play_count: " << us->video_play_count
                  << ", video_like_count: " << us->video_like_count << std::endl;
        mtx.commit();
    }

    std::cout << "按回车退出" << std::endl;
    getchar();
    return 0;
}
