#include <video.h>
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
    // 4. 实例化缓存同步操作对象
    ms_scaff::mq::declare_settings dsettings = {.exchange_type = ms_scaff::mq::DELAYED, .exchange = "delete_cache_exchange", .queue = "delete_cache_queue", .binding_key = "delete_cache_key", .delayed_ttl = 3000};
    auto cache_sync = std::make_shared<svc_video::CacheDelete>(mq_client, *redis, dsettings);

    // 1. 新增视频信息
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoData tb_video(mtx, rtx, cache_sync);
        vp_data::Video video("test_video_1", "title_muzimi", "summary_muzimi", "cover_muzimi", "test_fid", "user_id_1", 10, 146);
        video.set_status(vp_data::VideoStatus::TRANSCODING);
        tb_video.insert(video);
        mtx.commit();
    }

    // 2. 获取视频信息
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoData tb_video(mtx, rtx, cache_sync);
        auto video = tb_video.get("test_video_1");
        if (!video)
            return -1;

        std::cout << "video_id: " << video->video_id() << std::endl;
        std::cout << "title: " << video->title() << std::endl;
        std::cout << "summary: " << video->summary().get() << std::endl;
        std::cout << "cover_fid: " << video->cover_fid() << std::endl;
        std::cout << "video_fid: " << video->video_fid() << std::endl;
        std::cout << "uploader_uid: " << video->uploader_uid() << std::endl;
        std::cout << "status: " << (int)video->status() << std::endl;
        std::cout << "duration: " << video->duration() << std::endl;
        std::cout << "size: " << video->size() << std::endl;
        std::cout << "upload_time: " << boost::posix_time::to_simple_string(video->upload_time()) << std::endl;
    }

    std::cout << "按回车更新视频信息" << std::endl;
    getchar();
    // 3. 获取视频信息
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoData tb_video(mtx, rtx, cache_sync);
        auto video = tb_video.getFromDb("test_video_1");
        if (!video)
            return -1;
        video->set_status(vp_data::VideoStatus::TRANSCODE_FAILED);
        video->set_title("关注塔菲喵");
        video->set_summary(std::string("关注塔菲喵，关注塔菲谢谢喵"));
        video->set_uploader_uid("永雏塔菲");
        tb_video.update(video);
        mtx.commit();
    }
    std::cout << "等待更新操作缓存删除完成...按回车获取视频列表" << std::endl;
    getchar();
    // 5. 获取视频列表
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoData tb_video(mtx, rtx, cache_sync);

        auto video_list = tb_video.list({"video_1", "video_2", "test_video_1"});

        std::cout << "video_1: " << video_list["video_1"]->title() << std::endl;
        std::cout << "video_2: " << video_list["video_2"]->title() << std::endl;
        std::cout << "test_video_1: " << video_list["test_video_1"]->title() << std::endl;
    }

    std::cout << "按回车删除视频信息" << std::endl;
    getchar();
    // 6. 删除视频信息
    {
        odb::transaction mtx(mql->begin());
        auto rtx = redis->transaction(false, false);
        vp_data::VideoData tb_video(mtx, rtx, cache_sync);
        tb_video.remove("test_video_1");
        mtx.commit();
    }

    std::cout << "等待延迟删除缓存信息...按回车终止程序" << std::endl;
    getchar();
    return 0;
}
