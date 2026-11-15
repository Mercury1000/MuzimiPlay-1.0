#include "file.h"

namespace vp_data {
FileData::FileData(odb::database &db) : _db(db) {}

void FileData::insert(File &file) {
    _db.persist(file);
}

void FileData::update(File &file) {
    _db.update(file);
}

void FileData::remove(const std::string &file_id) {
    typedef odb::query<File> Query;
    _db.erase_query<File>(Query::file_id == file_id);
}

File::ptr FileData::selectById(const std::string &file_id) {
    typedef odb::query<File> Query;
    return File::ptr(_db.query_one<File>(Query::file_id == file_id));
}
} // namespace vp_data
