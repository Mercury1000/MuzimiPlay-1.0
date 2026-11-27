#pragma once
#include <microservice_scaffold/odb.h>
#include <microservice_scaffold/log.h>
#include "data.h"
#include "data-odb.hxx"

namespace vp_data {
class FileData {
    public:
    using ptr = std::shared_ptr<FileData>;
    FileData(odb::transaction &mtx);
    void insert(File &file);
    void update(File &file); // update的对象必须是通过select获取的持久化对象
    void remove(const std::string &file_id);
    File::ptr selectById(const std::string &file_id);

    private:
    // 1. 向数据库新增文件元信息
    void insertToDb(File &file);
    // 2. 更新数据库文件元信息
    void updateToDb(File &file);
    // 3. 从数据库删除文件元信息
    void removeFromDb(const std::string &file_id);
    // 4. 从数据库获取文件元信息
    File::ptr selectFromDb(const std::string &file_id);

    private:
    odb::transaction &_mtx;
    odb::database &_db;
};

} // namespace vp_data
