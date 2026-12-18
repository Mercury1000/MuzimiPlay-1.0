#include <video_like.h>
#include <common/error.h>
#include <iostream>

int main() {
    ms_scaff::log::log_init();
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};
    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    const std::string video_id = "video_like_test";

    // 1. 新增点赞关系
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            tbl_like.insert("user_like_1", video_id);
            tbl_like.insert("user_like_2", video_id);
            tbl_like.insert("user_like_3", video_id);
            mtx.commit();
            std::cout << "新增点赞关系成功: " << video_id << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << "新增点赞关系失败: " << e.what() << std::endl;
        }
    }

    // 2. 判断点赞关系
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            bool liked = tbl_like.judge(video_id, "user_like_1");
            bool not_liked = tbl_like.judge(video_id, "user_like_9");
            std::cout << "user_like_1 是否点赞: " << (liked ? "是" : "否") << std::endl;
            std::cout << "user_like_9 是否点赞: " << (not_liked ? "是" : "否") << std::endl;
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << "判断点赞关系失败: " << e.what() << std::endl;
        }
    }

    // 3. 取消单个用户的点赞
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            tbl_like.cancel("user_like_2", video_id);
            mtx.commit();
            std::cout << "取消 user_like_2 的点赞成功" << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << "取消点赞失败: " << e.what() << std::endl;
        }
    }

    // 4. 复核取消结果
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            bool liked = tbl_like.judge(video_id, "user_like_2");
            std::cout << "取消后 user_like_2 是否点赞: " << (liked ? "是" : "否") << std::endl;
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << "复核点赞关系失败: " << e.what() << std::endl;
        }
    }

    // 5. 删除该视频的全部点赞数据
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            tbl_like.remove(video_id);
            mtx.commit();
            std::cout << "删除视频全部点赞数据成功: " << video_id << std::endl;
        } catch (const vp_error::VpException &e) {
            std::cerr << "删除视频点赞数据失败: " << e.what() << std::endl;
        }
    }

    // 6. 复核删除结果
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoLikeData tbl_like(mtx);
            bool liked = tbl_like.judge(video_id, "user_like_1");
            std::cout << "删除后 user_like_1 是否点赞: " << (liked ? "是" : "否") << std::endl;
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << "复核删除结果失败: " << e.what() << std::endl;
        }
    }
    return 0;
}
