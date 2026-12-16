#include "videoid_list.h"
#include <microservice_scaffold/util.h>

namespace vp_data {
const size_t VideoIDListData::_expire_time = 600;
const size_t VideoIDListData::_list_cache_size = 1000;
const std::string VideoIDListData::_key_main_page_list = "main_page_list";
const std::string VideoIDListData::_key_user_page_list_prefix = "user_page_list_";
const std::string VideoIDListData::_key_category_page_list_prefix = "category_page_list_";
const std::string VideoIDListData::_key_tag_page_list_prefix = "tag_page_list_";

// 分页偏移量，页码从1开始，与数据库分页(DESC_LIMIT_PAGE)保持一致
static size_t page_offset(size_t page, size_t size) {
    return (page > 0 ? page - 1 : 0) * size;
}

VideoIDListData::VideoIDListData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync)
    : _db(mtx.database()), _redis(redis), _cache_sync(cache_sync) {}

std::vector<std::string> VideoIDListData::getMainPageList(size_t page, size_t size) {
    std::vector<std::string> result;
    // 先从缓存中获取数据
    result = getMainPageListFromCache(page, size);
    // 如果获取了足量数据，则直接返回
    if (result.size() == size)
        return result;
    // 从数据库中获取 , 缓存未命中则添加缓存
    if (result.empty() && size <= _list_cache_size) {
        // 添加1000条数据到缓存
        auto list = getMainPageListFromDb(0, _list_cache_size);
        insertMainPageListToCache(list);
        // 此时list中包含了1000条数据，根据page和size获取当前页数据
        for (size_t i = page_offset(page, size); i < page_offset(page, size) + size && i < list.size(); i++) {
            result.push_back(list[i].video_id);
        }
    } else {
        // 缓存数据不足，从数据库中获取
        result.clear();
        auto list = getMainPageListFromDb(page, size);
        for (auto &item : list) {
            result.push_back(item.video_id);
        }
    }
    return result;
}

VideoUserStatusIdList::ptr VideoIDListData::getUserPageList(const std::string &uid, VideoStatus status, size_t page, size_t size) {
    VideoUserStatusIdList::ptr result = std::make_shared<VideoUserStatusIdList>();
    result->total = getUserPageListCountFromDb(uid, status);
    if (status == VideoStatus::ONLINE) {
        // 在线状态视频有缓存，先从缓存中获取当前页
        result->videos = getUserPageListFromCache(uid, page, size);
        if (!result->videos.empty()) return result;
        // 缓存未命中，从数据库全量获取(最多缓存条数)写入缓存，再按请求页码切片
        auto list = getUserPageListFromDb(uid, status, 0, _list_cache_size);
        insertUserPageListToCache(uid, list);
        for (size_t i = page_offset(page, size); i < page_offset(page, size) + size && i < list.size(); i++) {
            result->videos.push_back(list[i].video_id);
        }
    } else {
        // 非在线状态视频不走缓存，直接从数据库分页获取
        auto list = getUserPageListFromDb(uid, status, page, size);
        for (auto &item : list) {
            result->videos.push_back(item.video_id);
        }
    }
    return result;
}

std::vector<std::string> VideoIDListData::getCategoryPageList(size_t category_type, size_t page, size_t size) {
    std::vector<std::string> result;
    // 先从缓存中获取数据
    result = getCategoryPageListFromCache(category_type, page, size);
    // 如果获取了足量数据，则直接返回
    if (result.size() == size)
        return result;

    // 从数据库中获取 , 缓存未命中则添加缓存
    if (result.empty() && size <= _list_cache_size) {
        // 添加1000条数据到缓存
        auto list = getCategoryPageListFromDb(category_type, 0, _list_cache_size);
        insertCategoryPageListToCache(category_type, list);
        // 此时list中包含了1000条数据，根据page和size获取当前页数据
        for (size_t i = page_offset(page, size); i < page_offset(page, size) + size && i < list.size(); i++) {
            result.push_back(list[i].video_id);
        }
    } else {
        // 缓存数据不足，直接从数据库中获取
        result.clear();
        auto list = getCategoryPageListFromDb(category_type, page, size);
        for (auto &item : list) {
            result.push_back(item.video_id);
        }
    }
    return result;
}
std::vector<std::string> VideoIDListData::getTagPageList(size_t tag_type, size_t page, size_t size) {
    std::vector<std::string> result;
    // 先从缓存中获取数据
    result = getTagPageListFromCache(tag_type, page, size);
    // 如果获取了足量数据，则直接返回
    if (result.size() == size)
        return result;

    // 从数据库中获取 , 缓存未命中则添加缓存
    if (result.empty() && size <= _list_cache_size) {
        // 添加1000条数据到缓存
        auto list = getTagPageListFromDb(tag_type, 0, _list_cache_size);
        insertTagPageListToCache(tag_type, list);
        // 此时list中包含了1000条数据，根据page和size获取当前页数据
        for (size_t i = page_offset(page, size); i < page_offset(page, size) + size && i < list.size(); i++) {
            result.push_back(list[i].video_id);
        }
    } else {
        // 缓存数据不足，直接从数据库中获取
        result.clear();
        auto list = getTagPageListFromDb(tag_type, page, size);
        for (auto &item : list) {
            result.push_back(item.video_id);
        }
    }
    return result;
}
StatusVideoList::ptr VideoIDListData::getStatusVideoList(VideoStatus status, size_t page, size_t size) {
    return getStatusVideoListFromDb(status, page, size);
}
std::vector<VideoMainIdList> VideoIDListData::getMainPageListFromDb(size_t page, size_t size) {
    try {
        typedef odb::query<VideoMainIdList> Query;
        typedef odb::result<VideoMainIdList> Result;
        Query cond(Query::status == VideoStatus::ONLINE);
        Result res(_db.query<VideoMainIdList>(cond + DESC_LIMIT_PAGE(page, size)));

        std::vector<VideoMainIdList> list;
        for (auto &item : res)
            list.push_back(item);

        return list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取首页视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
std::vector<VideoUserPlayIdList> VideoIDListData::getUserPageListFromDb(const std::string &uid, VideoStatus status, size_t page, size_t size) {
    try {
        typedef odb::query<VideoUserPlayIdList> Query;
        typedef odb::result<VideoUserPlayIdList> Result;
        Query cond;
        if (status == VideoStatus::UNKNOWN) {
            cond = Query((Query::status != VideoStatus::TRANSCODE_FAILED &&
                          Query::status != VideoStatus::TRANSCODING &&
                          Query::uploader_uid == uid));
        } else {
            cond = Query((Query::status == status && Query::uploader_uid == uid));
        }
        Result res(_db.query<VideoUserPlayIdList>(cond + DESC_LIMIT_PAGE(page, size)));

        std::vector<VideoUserPlayIdList> list;
        for (auto &item : res)
            list.push_back(item);

        return list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取用户视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

size_t VideoIDListData::getUserPageListCountFromDb(const std::string &uid, VideoStatus status) {
    try {
        typedef odb::query<VideoUserPlayIdListCount> Query;
        typedef odb::result<VideoUserPlayIdListCount> Result;
        Query cond;
        if (status == VideoStatus::UNKNOWN) {
            cond = Query((Query::status != VideoStatus::TRANSCODE_FAILED &&
                          Query::status != VideoStatus::TRANSCODING &&
                          Query::uploader_uid == uid));
        } else {
            cond = Query((Query::status == status && Query::uploader_uid == uid));
        }

        VideoUserPlayIdListCount::ptr res(_db.query_one<VideoUserPlayIdListCount>(cond));
        return res->count;
    } catch (const odb::exception &e) {
        ERR("从数据库获取用户视频列表数量失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

std::vector<VideoCategoryPlayIdList> VideoIDListData::getCategoryPageListFromDb(size_t category_type, size_t page, size_t size) {
    try {
        typedef odb::query<VideoCategoryPlayIdList> Query;
        typedef odb::result<VideoCategoryPlayIdList> Result;
        Query cond(Query::VideoCategoryTag::category_id == category_type && Query::Video::status == VideoStatus::ONLINE);
        Result res(_db.query<VideoCategoryPlayIdList>(cond + DESC_LIMIT_PAGE(page, size)));

        std::vector<VideoCategoryPlayIdList> list;
        for (auto &item : res)
            list.push_back(item);

        return list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取分类视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
std::vector<VideoTagPlayIdList> VideoIDListData::getTagPageListFromDb(size_t tag_type, size_t page, size_t size) {
    try {
        typedef odb::query<VideoCategoryPlayIdList> Query;
        typedef odb::result<VideoTagPlayIdList> Result;
        Query cond(Query::VideoCategoryTag::tag_id == tag_type && Query::Video::status == VideoStatus::ONLINE);
        Result res(_db.query<VideoTagPlayIdList>(cond + DESC_LIMIT_PAGE(page, size)));

        std::vector<VideoTagPlayIdList> list;
        for (auto &item : res)
            list.push_back(item);

        return list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取标签视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
StatusVideoList::ptr VideoIDListData::getStatusVideoListFromDb(VideoStatus status, size_t page, size_t size) {
    try {
        typedef odb::query<VideoStatusIdList> Query;
        typedef odb::result<VideoStatusIdList> Result;
        Query cond;
        if (status != VideoStatus::UNKNOWN)
            cond = Query(Query::status == status);

        Result res(_db.query<VideoStatusIdList>(cond + DESC_LIMIT_PAGE(page, size)));

        typedef odb::query<VideoStatusCount> CountQuery;
        VideoStatusCount::ptr count_res(_db.query_one<VideoStatusCount>(cond));

        StatusVideoList::ptr list = std::make_shared<StatusVideoList>();
        if (count_res) list->total = count_res->count;
        for (auto &item : res)
            list->videos.push_back(item.video);

        return list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取状态视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
std::vector<std::string> VideoIDListData::getMainPageListFromCache(size_t page, size_t size) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getMainPageListKey();
        std::vector<std::string> result;
        // 首页要"最新上传在前"，ZSET 默认升序，所以用 zrevrange 倒序按排名取
        redis.zrevrange(key, page_offset(page, size), page_offset(page, size) + size - 1, std::back_inserter(result));
        return result;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取首页视频列表失败: {}", e.what());
        return {};
    }
}

std::vector<std::string> VideoIDListData::getUserPageListFromCache(const std::string &uid, size_t page, size_t size) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getUserPageListKey(uid);
        std::vector<std::string> result;
        redis.zrevrange(key, page_offset(page, size), page_offset(page, size) + size - 1, std::back_inserter(result));
        return result;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取用户视频列表失败: {}", e.what());
        return {};
    }
}
std::vector<std::string> VideoIDListData::getCategoryPageListFromCache(size_t category_type, size_t page, size_t size) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCategoryPageListKey(category_type);
        std::vector<std::string> result;
        redis.zrevrange(key, page_offset(page, size), page_offset(page, size) + size - 1, std::back_inserter(result));
        return result;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取分类视频列表失败: {}", e.what());
        return {};
    }
}
std::vector<std::string> VideoIDListData::getTagPageListFromCache(size_t tag_type, size_t page, size_t size) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getTagPageListKey(tag_type);
        std::vector<std::string> result;
        redis.zrevrange(key, page_offset(page, size), page_offset(page, size) + size - 1, std::back_inserter(result));
        return result;
    } catch (const sw::redis::Error &e) {
        ERR("从缓存获取标签视频列表失败: {}", e.what());
        return {};
    }
}

void VideoIDListData::insertMainPageListToCache(const std::vector<VideoMainIdList> &list) {
    if (list.empty()) return;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getMainPageListKey();
        std::unordered_map<std::string, double> video_ids;
        for (auto &item : list) {
            video_ids[item.video_id] = (double)boost::posix_time::to_time_t(item.order_field);
        }
        redis.zadd(key, video_ids.begin(), video_ids.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));
    } catch (const sw::redis::Error &e) {
        ERR("新增首页视频列表到缓存失败: {}", e.what());
    }
}
void VideoIDListData::insertUserPageListToCache(const std::string &uid, const std::vector<VideoUserPlayIdList> &list) {
    if (list.empty()) return;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getUserPageListKey(uid);
        std::unordered_map<std::string, double> video_ids;
        for (auto &item : list) {
            video_ids[item.video_id] = (double)(item.order_field);
        }
        redis.zadd(key, video_ids.begin(), video_ids.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));
    } catch (const sw::redis::Error &e) {
        ERR("新增用户视频列表到缓存失败: {}", e.what());
    }
}
void VideoIDListData::insertCategoryPageListToCache(size_t category_type, const std::vector<VideoCategoryPlayIdList> &list) {
    if (list.empty()) return;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCategoryPageListKey(category_type);
        std::unordered_map<std::string, double> video_ids;
        for (auto &item : list) {
            video_ids[item.video_id] = (double)(item.order_field);
        }
        redis.zadd(key, video_ids.begin(), video_ids.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));
    } catch (const sw::redis::Error &e) {
        ERR("新增分类视频列表到缓存失败: {}", e.what());
    }
}
void VideoIDListData::insertTagPageListToCache(size_t tag_type, const std::vector<VideoTagPlayIdList> &list) {
    if (list.empty()) return;
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getTagPageListKey(tag_type);
        std::unordered_map<std::string, double> video_ids;
        for (auto &item : list) {
            video_ids[item.video_id] = (double)(item.order_field);
        }
        redis.zadd(key, video_ids.begin(), video_ids.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));
    } catch (const sw::redis::Error &e) {
        ERR("新增标签视频列表到缓存失败: {}", e.what());
    }
}

void VideoIDListData::syncPageListCache(const std::string &vid, const std::string uid, size_t category_type, std::vector<size_t> tag_type) {
    syncMainPageCache(vid);
    syncUserPageCache(uid);
    syncCategoryPageCache(category_type, vid);
    for (auto &tag_type : tag_type) {
        syncTagPageCache(tag_type, vid);
    }
}
void VideoIDListData::syncMainPageCache(const std::string &vid) {
    std::string key = getMainPageListKey();
    bool need_sync = false;
    {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        // 判断缓存是否存在该视频,存在则进行缓存同步
        auto score = redis.zscore(key, vid);
        if (score) {
            need_sync = true;
        } else {
            // 判断缓存视频条数是否足够，不够则进行缓存同步
            auto size = redis.zcard(key);
            if (static_cast<size_t>(size) < _list_cache_size) need_sync = true;
        }
    }
    if (need_sync) syncCache(key);
}
void VideoIDListData::syncUserPageCache(const std::string &uid) {
    std::string key = getUserPageListKey(uid);
    syncCache(key);
}
void VideoIDListData::syncCategoryPageCache(size_t category_type, const std::string &vid) {
    std::string key = getCategoryPageListKey(category_type);
    bool need_sync = false;
    {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        // 判断缓存是否存在该视频,存在则进行缓存同步
        auto score = redis.zscore(key, vid);
        if (score) {
            need_sync = true;
        } else {
            // 判断缓存视频条数是否足够，不够则进行缓存同步
            auto size = redis.zcard(key);
            if (static_cast<size_t>(size) < _list_cache_size) need_sync = true;
        }
    }
    if (need_sync) syncCache(key);
}
void VideoIDListData::syncTagPageCache(size_t tag_type, const std::string &vid) {
    std::string key = getTagPageListKey(tag_type);
    bool need_sync = false;
    {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        // 判断缓存是否存在该视频,存在则进行缓存同步
        auto score = redis.zscore(key, vid);
        if (score) {
            need_sync = true;
        } else {
            // 判断缓存视频条数是否足够，不够则进行缓存同步
            auto size = redis.zcard(key);
            if (static_cast<size_t>(size) < _list_cache_size) need_sync = true;
        }
    }
    if (need_sync) syncCache(key);
}

void VideoIDListData::syncCache(const std::string &key) {
    _cache_sync->sync(key);
}

std::string VideoIDListData::getMainPageListKey() {
    return _key_main_page_list;
}
std::string VideoIDListData::getUserPageListKey(const std::string &uid) {
    return _key_user_page_list_prefix + uid;
}
std::string VideoIDListData::getCategoryPageListKey(size_t category_type) {
    return _key_category_page_list_prefix + std::to_string(category_type);
}
std::string VideoIDListData::getTagPageListKey(size_t tag_type) {
    return _key_tag_page_list_prefix + std::to_string(tag_type);
}

} // namespace vp_data