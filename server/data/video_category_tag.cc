#include "video_category_tag.h"
#include <common/error.h>

namespace vp_data {
VideoCategoryTagData::VideoCategoryTagData(odb::transaction &mtx)
    : _db(mtx.database()) {}

void VideoCategoryTagData::insert(const std::string &video_id, size_t category_id, size_t tag_id) {
    try {
        VideoCategoryTag video_category_tag(video_id, category_id, tag_id);
        _db.persist(video_category_tag);
    } catch (const odb::exception &e) {
        ERR("新增视频分类标签到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void VideoCategoryTagData::remove(const std::string &video_id) {
    try {
        typedef odb::query<VideoCategoryTag> Query;
        _db.erase_query<VideoCategoryTag>(Query::video_id == video_id);
    } catch (const odb::exception &e) {
        ERR("删除视频分类标签到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void VideoCategoryTagData::getCategoryTags(const std::string &video_id, size_t &category_id, std::vector<size_t> &tag_ids) {
    try {
        typedef odb::query<VideoCategoryTag> Query;
        typedef odb::result<VideoCategoryTag> Result;
        auto result = _db.query<VideoCategoryTag>(Query::video_id == video_id);
        if (result.empty()) {
            WRN("视频分类标签为空: {}", video_id);
            throw vp_error::VpException(vp_error::VpError::DATA_ERROR);
        }
        category_id = result.begin()->category_id();
        for (auto &r : result) {
            if (r.category_id() != category_id) {
                ERR("一个视频只能存在一个分类：{}", video_id);
                throw vp_error::VpException(vp_error::VpError::DATA_ERROR);
            }
            tag_ids.push_back(r.tag_id());
        }

    } catch (const odb::exception &e) {
        ERR("获取视频分类标签关系到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

} // namespace vp_data