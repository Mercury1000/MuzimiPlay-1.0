#include "video_like.h"
#include "common/error.h"

namespace vp_data {
VideoLikeData::VideoLikeData(odb::transaction &mtx) : _db(mtx.database()) {}

void VideoLikeData::insert(const std::string &user_id, const std::string &video_id) {
    try {
        VideoLike video_like(user_id, video_id);
        _db.persist(video_like);
    } catch (const odb::exception &e) {
        ERR("新增视频点赞到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void VideoLikeData::cancel(const std::string &user_id, const std::string &video_id) {
    try {
        typedef odb::query<VideoLike> Query;
        _db.erase_query<VideoLike>(Query::user_id == user_id && Query::video_id == video_id);
    } catch (const odb::exception &e) {
        ERR("取消视频点赞到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void VideoLikeData::remove(const std::string &video_id) {
    try {
        typedef odb::query<VideoLike> Query;
        _db.erase_query<VideoLike>(Query::video_id == video_id);
    } catch (const odb::exception &e) {
        ERR("从数据库删除视频所有点赞数据失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

bool VideoLikeData::judge(const std::string &video_id, const std::string &user_id) {
    try {
        typedef odb::query<VideoLike> Query;
        auto ret = _db.query_one<VideoLike>(Query::video_id == video_id && Query::user_id == user_id);
        return ret != nullptr;
    } catch (const odb::exception &e) {
        ERR("从数据库判断用户视频点赞关系失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

} // namespace vp_data