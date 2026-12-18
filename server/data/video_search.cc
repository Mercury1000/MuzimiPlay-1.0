#include "video_search.h"

namespace vp_data {
const std::string VideoSearchData::_index_name = "video";
const float VideoSearchData::_title_boost = 3.0;
const float VideoSearchData::_desc_boost = 1.0;
const std::string VideoSearchData::_key_video_id = "videoId";
const std::string VideoSearchData::_key_video_title = "videoTitle";
const std::string VideoSearchData::_key_video_desc = "videoDesc";
const std::string VideoSearchData::_key_video_status = "videoStatus";

VideoSearchData::VideoSearchData(ms_scaff::elastic::ESClient::ptr &es_client)
    : _es_client(es_client) {}

void VideoSearchData::init(ms_scaff::elastic::ESClient::ptr &es_client) {
    // 创建索引
    ms_scaff::elastic::Indexer indexer(_index_name);
    indexer.tokenizer("ikmax");

    auto video_id = indexer.field(_key_video_id);
    video_id->type("keyword");
    auto status = indexer.field(_key_video_status);
    status->type("boolean");

    auto title = indexer.field(_key_video_title);
    title->analyzer("ikmax");
    title->type("text");
    title->boost(_title_boost);
    auto desc = indexer.field(_key_video_desc);
    desc->analyzer("ikmax");
    desc->type("text");
    desc->boost(_desc_boost);

    bool ret = es_client->create(indexer);
    if (!ret) {
        ERR("创建视频索引失败！");
        abort();
    }
    DBG("创建视频索引成功！");
}
void VideoSearchData::insert(const std::string &vid, const std::string &title, const std::string &desc, bool status) {
    ms_scaff::elastic::Inserter inserter(_index_name, vid);
    inserter.add(_key_video_id, vid);
    inserter.add(_key_video_title, title);
    inserter.add(_key_video_desc, desc);
    inserter.add(_key_video_status, status);

    bool ret = _es_client->insert(inserter);
    if (!ret) {
        ERR("插入视频信息到ES失败！");
        throw vp_error::VpException(vp_error::VpError::ELASTIC_OP_FAILED);
    }
}
void VideoSearchData::update(const std::string &vid, const std::string &title, const std::string &desc, bool status) {

    ms_scaff::elastic::Inserter inserter(_index_name, vid);
    inserter.add(_key_video_id, vid);
    inserter.add(_key_video_title, title);
    inserter.add(_key_video_desc, desc);
    inserter.add(_key_video_status, status);

    bool ret = _es_client->insert(inserter);
    if (!ret) {
        ERR("更新视频信息到ES失败！");
        throw vp_error::VpException(vp_error::VpError::ELASTIC_OP_FAILED);
    }
}

void VideoSearchData::remove(const std::string &vid) {
    ms_scaff::elastic::Deleter deleter(_index_name, vid);
    bool ret = _es_client->remove(deleter);
    if (!ret) {
        WRN("从ES删除视频信息失败！");
    }
}

void VideoSearchData::remove() {
    bool ret = _es_client->remove(_index_name);
    if (!ret) {
        ERR("从ES删除视频索引失败！");
        throw vp_error::VpException(vp_error::VpError::ELASTIC_OP_FAILED);
    }
}

std::vector<std::string> VideoSearchData::search(const std::string &key, size_t page, size_t size) {
    // 边界保护：page 从 1 开始计数，size 至少为 1，避免无符号下溢
    if (page < 1) {
        page = 1;
    }
    if (size < 1) {
        size = 1;
    }

    ms_scaff::elastic::Searcher searcher(_index_name);
    auto query = searcher.query();
    auto must = query->must();
    auto multi_match = must->multi_match();
    multi_match->appendField(_key_video_title);
    multi_match->appendField(_key_video_desc);
    multi_match->setQuery(key);
    query->must_not()->term(_key_video_status)->setValue(false);
    searcher.from((page - 1) * size);
    searcher.size(size);

    auto res = _es_client->search(searcher);
    if (!res) {
        ERR("es检索视频信息失败！");
        throw vp_error::VpException(vp_error::VpError::ELASTIC_OP_FAILED);
    }
    Json::Value JsonValue = *res;
    if (JsonValue.isNull()) {
        INF("关键字 `{}` 检索结果为空", key);
        return {};
    }
    std::vector<std::string> video_ids;
    if (!JsonValue.isArray()) {
        ERR("检索结果错误：{}", *ms_scaff::util::JSON::serialize(JsonValue));
        throw vp_error::VpException(vp_error::VpError::ELASTIC_OP_FAILED);
    }

    int sz = JsonValue.size();
    for (int i = 0; i < sz; i++) {
        std::string video_id = JsonValue[i][_key_video_id].asString();
        if (video_id.empty()) continue;
        video_ids.push_back(video_id);
    }
    return video_ids;
}

} // namespace vp_data