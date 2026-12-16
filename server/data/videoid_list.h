#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/redis.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"
#include <common/error.h>
#include <common/sync.h>

namespace vp_data {

class VideoIDListData {
    public:
    using ptr = std::shared_ptr<VideoIDListData>;
    VideoIDListData(odb::transaction &mtx, const std::shared_ptr<sw::redis::Redis> &redis, const vp_sync::CacheSync::ptr &cache_sync);
    std::vector<std::string> getMainPageList(size_t page, size_t size);
    VideoUserStatusIdList::ptr getUserPageList(const std::string &uid, VideoStatus status, size_t page, size_t size);
    std::vector<std::string> getCategoryPageList(size_t category_type, size_t page, size_t size);
    std::vector<std::string> getTagPageList(size_t tag_type, size_t page, size_t size);
    StatusVideoList::ptr getStatusVideoList(VideoStatus status, size_t page, size_t size);
    void syncPageListCache(const std::string &vid, const std::string uid, size_t category_type, std::vector<size_t> tag_type);

    private:
    std::string getMainPageListKey();
    std::string getUserPageListKey(const std::string &uid);
    std::string getCategoryPageListKey(size_t category_type);
    std::string getTagPageListKey(size_t tag_type);

    std::vector<VideoMainIdList> getMainPageListFromDb(size_t page, size_t size);
    std::vector<VideoUserPlayIdList> getUserPageListFromDb(const std::string &uid, VideoStatus status, size_t page, size_t size);
    size_t getUserPageListCountFromDb(const std::string &uid, VideoStatus status);
    std::vector<VideoCategoryPlayIdList> getCategoryPageListFromDb(size_t category_type, size_t page, size_t size);
    std::vector<VideoTagPlayIdList> getTagPageListFromDb(size_t tag_type, size_t page, size_t size);
    StatusVideoList::ptr getStatusVideoListFromDb(VideoStatus status, size_t page, size_t size);

    void insertMainPageListToCache(const std::vector<VideoMainIdList> &list);
    void insertUserPageListToCache(const std::string &uid, const std::vector<VideoUserPlayIdList> &list); // 用户视频列表较少，添加全量数据到缓存
    void insertCategoryPageListToCache(size_t category_type, const std::vector<VideoCategoryPlayIdList> &list);
    void insertTagPageListToCache(size_t tag_type, const std::vector<VideoTagPlayIdList> &list);

    std::vector<std::string> getMainPageListFromCache(size_t page, size_t size);
    std::vector<std::string> getUserPageListFromCache(const std::string &uid, size_t page, size_t size);
    std::vector<std::string> getCategoryPageListFromCache(size_t category_type, size_t page, size_t size);
    std::vector<std::string> getTagPageListFromCache(size_t tag_type, size_t page, size_t size);
    StatusVideoList::ptr getStatusVideoListFromCache(VideoStatus status, size_t page, size_t size);

    void syncMainPageCache(const std::string &vid);
    void syncUserPageCache(const std::string &uid);
    void syncCategoryPageCache(size_t category_type, const std::string &vid);
    void syncTagPageCache(size_t tag_type, const std::string &vid);
    void syncCache(const std::string &key);

    private:
    static const size_t _expire_time;
    static const size_t _list_cache_size;
    static const std::string _key_main_page_list;
    static const std::string _key_user_page_list_prefix;
    static const std::string _key_category_page_list_prefix;
    static const std::string _key_tag_page_list_prefix;

    odb::database &_db;
    std::shared_ptr<sw::redis::Redis> _redis;
    vp_sync::CacheSync::ptr _cache_sync;
};

} // namespace vp_data