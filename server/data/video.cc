#include "video.h"
#include "microservice_scaffold/util.h"

namespace vp_data {

const size_t VideoData::_expire_time = 3600;
const std::string VideoData::_cache_prefix = "cache_video_";
const std::string VideoData::_key_video_id = "videoId";
const std::string VideoData::_key_video_file_id = "videoFileId";
const std::string VideoData::_key_cover_file_id = "photoFileId";
const std::string VideoData::_key_upload_user_id = "userId";
const std::string VideoData::_key_audit_user_id = "checkerId";
const std::string VideoData::_key_video_title = "videoTitle";
const std::string VideoData::_key_video_desc = "videoDesc";
const std::string VideoData::_key_video_duration = "videoDuration";
const std::string VideoData::_key_video_size = "videoSize";
const std::string VideoData::_key_online_time = "videoUpTime";
const std::string VideoData::_key_video_status = "videoStatus";

VideoData::VideoData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _db(mtx.database()), _redis(redis), _cache_sync(cache_sync) {}

void VideoData::insert(Video &video) {
    try {
        insertToDb(video);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void VideoData::remove(const std::string &video_id) {
    try {
        removeFromDb(video_id);
        removeFromCache(video_id);
        _cache_sync->sync(getCacheKey(video_id));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void VideoData::update(Video::ptr &video) {
    try {
        updateToDb(video);
        removeFromCache(video->video_id());
        _cache_sync->sync(getCacheKey(video->video_id()));
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
Video::ptr VideoData::get(const std::string &video_id) {
    try {
        Video::ptr video = getVideoFromCache(video_id);
        if (video)
            return video;

        video = getVideoFromDb(video_id);
        if (video)
            insertToCache(video);
        return video;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
Video::ptr VideoData::getFromDb(const std::string &video_id) {
    return getVideoFromDb(video_id);
}

std::unordered_map<std::string, Video::ptr> VideoData::list(std::vector<std::string> video_ids) {
    try {
        std::unordered_map<std::string, Video::ptr> videos;
        for (const std::string &video_id : video_ids) {
            Video::ptr video = get(video_id);
            if (video) {
                videos[video_id] = video;
            } else {
                WRN("视频信息不存在：{}", video_id);
            }
        }
        return videos;
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void VideoData::insertToDb(Video &video) {
    try {
        _db.persist(video);
    } catch (const odb::exception &e) {
        ERR("数据库插入视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void VideoData::removeFromDb(const std::string &video_id) {
    try {
        typedef odb::query<Video> Query;
        _db.erase_query<Video>(Query::video_id == video_id);
    } catch (const odb::exception &e) {
        ERR("数据库删除视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void VideoData::updateToDb(Video::ptr &video) {
    try {
        _db.update(*video);
    } catch (const odb::exception &e) {
        ERR("数据库更新视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
Video::ptr VideoData::getVideoFromDb(const std::string &video_id) {
    try {
        typedef odb::query<Video> Query;
        return Video::ptr(_db.query_one<Video>(Query::video_id == video_id));
    } catch (const odb::exception &e) {
        ERR("数据库查询视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
void VideoData::insertToCache(Video::ptr &video) {
    try {
        std::string cache_key = getCacheKey(video->video_id());
        std::unordered_map<std::string, std::string> video_data;
        video_data[_key_video_id] = video->video_id();
        video_data[_key_video_file_id] = video->video_fid();
        video_data[_key_cover_file_id] = video->cover_fid();
        video_data[_key_upload_user_id] = video->uploader_uid();
        video_data[_key_video_duration] = std::to_string(video->duration());
        video_data[_key_video_size] = std::to_string(video->size());
        video_data[_key_video_status] = std::to_string((int)video->status());
        video_data[_key_online_time] = boost::posix_time::to_simple_string(video->upload_time());
        if (video->auditor_uid())
            video_data[_key_audit_user_id] = video->auditor_uid().get();
        video_data[_key_video_title] = video->title();
        if (video->summary())
            video_data[_key_video_desc] = video->summary().get();
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.hmset(cache_key, video_data.begin(), video_data.end());
        redis.expire(cache_key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));

    } catch (const sw::redis::Error &e) {
        ERR("缓存插入视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
void VideoData::removeFromCache(const std::string &video_id) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string cache_key = getCacheKey(video_id);
        redis.del(cache_key);
    } catch (const sw::redis::Error &e) {
        ERR("缓存删除视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
Video::ptr VideoData::getVideoFromCache(const std::string &video_id) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string cache_key = getCacheKey(video_id);
        std::unordered_map<std::string, std::string> video_data;
        redis.hgetall(cache_key, std::inserter(video_data, video_data.end()));
        if (video_data.empty()) {
            return nullptr;
        }
        Video::ptr video = std::make_shared<Video>();
        video->set_video_id(video_id);
        video->set_video_fid(video_data[_key_video_file_id]);
        video->set_cover_fid(video_data[_key_cover_file_id]);
        video->set_uploader_uid(video_data[_key_upload_user_id]);
        video->set_duration(std::stoi(video_data[_key_video_duration]));
        video->set_size(std::stoi(video_data[_key_video_size]));
        video->set_status((VideoStatus)std::stoi(video_data[_key_video_status]));
        video->set_upload_time(boost::posix_time::time_from_string(video_data[_key_online_time]));
        if (!video_data[_key_audit_user_id].empty())
            video->set_auditor_uid(video_data[_key_audit_user_id]);
        video->set_title(video_data[_key_video_title]);
        if (!video_data[_key_video_desc].empty())
            video->set_summary(video_data[_key_video_desc]);
        return video;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
std::string VideoData::getCacheKey(const std::string &video_id) {
    return _cache_prefix + video_id;
}

VideoDBData::VideoDBData(odb::transaction &mtx) : _db(mtx.database()) {}
Video::ptr VideoDBData::get(const std::string &video_id) {
    try {
        typedef odb::query<Video> Query;
        Video::ptr result(_db.query_one<Video>(Query::video_id == video_id));
        if (!result) {
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        return result;
    } catch (const odb::exception &e) {
        ERR("数据库查询视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void VideoDBData::set(Video::ptr &video) {
    try {
        _db.update(*video);
    } catch (const odb::exception &e) {
        ERR("数据库更新视频信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

} // namespace vp_data