#include "barrage.h"

namespace vp_data {

BarrageData::BarrageData(odb::transaction &mtx) : _db(mtx.database()) {}

void BarrageData::insert(Barrage &barrage) {
    try {
        _db.persist(barrage);
    } catch (const odb::exception &e) {
        ERR("新增弹幕到数据库失败: {}-{}", barrage.video_id(), e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void BarrageData::remove(const std::string &video_id) {
    try {
        typedef odb::query<Barrage> Query;
        _db.erase_query<Barrage>(Query::video_id == video_id);
    } catch (const odb::exception &e) {
        ERR("删除弹幕到数据库失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

std::vector<Barrage::ptr> BarrageData::list(const std::string &video_id) {
    try {
        std::vector<Barrage::ptr> barrage_list;
        typedef odb::query<BarragePtr> Query;
        typedef odb::result<BarragePtr> Result;
        Result barrages(_db.query<BarragePtr>(Query::video_id == video_id));
        for (auto &barrage : barrages) {
            barrage_list.push_back(barrage.barrage);
        }
        return barrage_list;
    } catch (const odb::exception &e) {
        ERR("从数据库获取弹幕列表失败: {}-{}", video_id, e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

} // namespace vp_data