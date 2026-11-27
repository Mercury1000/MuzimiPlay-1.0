#include <file.h>
#include <common/error.h>

int main() {
    // 1.创建数据库对象
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};

    auto handler = ms_scaff::odb::DBFactory::mysql(settings);
    try {
        odb::transaction tx(handler->begin());
        // 2.实例化FileData对象
        vp_data::FileData file_handler(tx);
        // 3.测试文件数据增删改查
        // vp_data::File file("file_id_001", "uploader_uid_001", "1024",
        // "/path/to/file", "video/mp4"); file_handler.insert(file); std::cout <<
        // "Inserted file with ID: " << file.id() << std::endl;

        // auto file = file_handler.selectById("file_id_001");
        // if (file)
        // {
        //     std::cout << "数据查询成功 " << std::endl;
        //     std::cout << "file_id: " << file->id() << std::endl;
        //     std::cout << "File path: " << file->path() << std::endl;
        //     std::cout << "File size: " << file->size() << std::endl;
        //     std::cout << "File uploader UID: " << file->uploader_uid() <<
        //     std::endl;
        // }
        // else
        // {
        //     std::cout << "File not found." << std::endl;
        // }
        // file->set_uploader_uid("uploader_uid_002");
        // file->set_size("3076");
        // file_handler.update(*file);
        file_handler.remove("file_id_001");
        tx.commit();
    } catch (const vp_error::VpException &e) {
        std::cout << "vp error: " << e.what() << std::endl;
    } catch (const std::exception &e) {
        std::cout << "error: " << e.what() << std::endl;
    }

    return 0;
}