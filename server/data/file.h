#pragma once
#include "data.h"
#include "data-odb.hxx"
#include <microservice_scaffold/odb.h>

namespace vp_data {
class FileData {
    public:
    using ptr = std::shared_ptr<FileData>;
    FileData(odb::database &db);
    void insert(File &file);
    void update(File &file); // update的对象必须是通过select获取的持久化对象
    void remove(const std::string &file_id);
    File::ptr selectById(const std::string &file_id);

    private:
    odb::database &_db;
};

} // namespace vp_data