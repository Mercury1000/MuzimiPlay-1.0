#pragma once
#include <video.h>
#include <video_like.h>
#include <video_count.h>
#include <videoid_list.h>
#include <video_search.h>
#include <video_category_tag.h>
#include <barrage.h>
#include <user.h>
#include <user_statistic.h>
#include <user_identify_role.h>
#include <session.h>
#include <base.pb.h>
#include <video.pb.h>
#include <message.pb.h>
#include <optional>
#include "svc_sync.h"
#include "data-odb.hxx"

namespace svc_video {

class SvcData {
    public:
    using ptr = std::shared_ptr<SvcData>;
    SvcData(const ms_scaff::odb::mysql_settings &ms,
            const ms_scaff::redis::redis_settings &rs,
            ms_scaff::elastic::ESClient::ptr &es_client,
            ms_scaff::mq::MQClient::ptr &mq_client,
            const ms_scaff::mq::declare_settings &delete_cache_settings,
            const ms_scaff::mq::declare_settings &cache_to_db_settings,
            ms_scaff::mq::Publisher::ptr &del_file_publisher,
            ms_scaff::mq::Publisher::ptr &transcode_publisher);

    void newVideo(const std::string &ssid, const api_message::NewVideoInfo &info);
    void delVideo(const std::string &ssid, const std::string &video_id);
    bool judgeLike(const std::string &ssid, const std::string &video_id);
    void likeVideo(const std::string &ssid, const std::string &video_id);
    void playVideo(const std::string &video_id);
    void newBarrage(const std::string &ssid, const api_message::BarrageInfo &info);
    std::vector<api_message::BarrageInfo> getBarrage(const std::string &video_id);
    void checkVideo(const std::string &ssid, const std::string &video_id, bool is_pass);
    void onlineVideo(const std::string &ssid, const std::string &video_id);
    void offlineVideo(const std::string &ssid, const std::string &video_id);
    std::vector<api_message::VideoInfo> getUserPageList(const std::string &ssid, const std::optional<std::string> uid, size_t page, size_t size);
    std::vector<api_message::VideoInfo> getMainPageList(size_t page, size_t size);
    std::vector<api_message::VideoInfo> getCategoryPageList(size_t category_id, size_t page, size_t size);
    std::vector<api_message::VideoInfo> getTagPageList(size_t tag_id, size_t page, size_t size);
    std::vector<api_message::VideoInfo> getSearchPageList(const std::string &search_key, size_t page, size_t size);
    std::pair<size_t, std::vector<api_message::VideoInfo>> getStatusVideoList(vp_data::VideoStatus status, size_t page, size_t size);

    private:
    std::string getSessionUser(const std::string &ssid, odb::transaction &mtx, sw::redis::Transaction &rtx);
    std::vector<api_message::VideoInfo> getVideoInfoList(const std::vector<std::string> &video_ids, odb::transaction &mtx, sw::redis::Transaction &rtx, const std::string &dst_uid = "");

    private:
    std::shared_ptr<odb::database> _mql;
    std::shared_ptr<sw::redis::Redis> _redis;
    ms_scaff::elastic::ESClient::ptr _es_client;
    vp_sync::CacheSync::ptr _delete_cache_sync;
    vp_sync::CacheSync::ptr _cache_to_db_sync;
    ms_scaff::mq::Publisher::ptr _del_file_publisher;
    ms_scaff::mq::Publisher::ptr _transcode_publisher;
};
} // namespace svc_video