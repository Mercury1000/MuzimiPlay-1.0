#pragma once
#include <microservice_scaffold/log.h>
#include <microservice_scaffold/util.h>
#include <microservice_scaffold/elastic.h>
#include <common/error.h>

#include "data.h"
#include "data-odb.hxx"

namespace vp_data {

class VideoSearchData {

    public:
    using ptr = std::shared_ptr<VideoSearchData>;
    // 构造函数中不要忘了创建索引
    VideoSearchData(ms_scaff::elastic::ESClient::ptr &es_client);
    static void init(ms_scaff::elastic::ESClient::ptr &es_client);
    void insert(const std::string &vid, const std::string &title, const std::string &desc, bool status);
    void update(const std::string &vid, const std::string &title, const std::string &desc, bool status);
    void remove(const std::string &vid);
    void remove(); // 删除索引
    std::vector<std::string> search(const std::string &key, size_t page, size_t size);

    private:
    static const std::string _index_name;
    static const float _title_boost;
    static const float _desc_boost;
    static const std::string _key_video_id;
    static const std::string _key_video_title;
    static const std::string _key_video_desc;
    static const std::string _key_video_status;

    ms_scaff::elastic::ESClient::ptr _es_client;
};

} // namespace vp_data
