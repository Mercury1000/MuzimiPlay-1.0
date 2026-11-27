#include "file.h"
#include <common/error.h>

namespace vp_data {
FileData::FileData(odb::transaction &mtx) : _mtx(mtx), _db(_mtx.database()) {}

void FileData::insert(File &file) {
    try {
        insertToDb(file);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void FileData::update(File &file) {
    try {
        updateToDb(file);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void FileData::remove(const std::string &file_id) {
    try {
        removeFromDb(file_id);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

File::ptr FileData::selectById(const std::string &file_id) {
    try {
        return selectFromDb(file_id);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void FileData::insertToDb(File &file) {
    try {
        _db.persist(file);
    } catch (const odb::exception &e) {
        ERR("新增文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void FileData::updateToDb(File &file) {
    try {
        _db.update(file);
    } catch (const odb::exception &e) {
        ERR("更新文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

void FileData::removeFromDb(const std::string &file_id) {
    try {
        typedef odb::query<File> Query;
        _db.erase_query<File>(Query::file_id == file_id);
    } catch (const odb::exception &e) {
        ERR("删除文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}

File::ptr FileData::selectFromDb(const std::string &file_id) {
    try {
        typedef odb::query<File> Query;
        return File::ptr(_db.query_one<File>(Query::file_id == file_id));
    } catch (const odb::exception &e) {
        ERR("获取文件元信息失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::DATABASE_OP_FAILED);
    }
}
} // namespace vp_data
