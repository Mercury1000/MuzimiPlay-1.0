#include <video_category_tag.h>
#include <common/error.h>

int main() {
    ms_scaff::log::log_init();
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};
    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoCategoryTagData tbl_tag(mtx);
            tbl_tag.insert("video_1", 1, 1);
            tbl_tag.insert("video_1", 1, 2);
            tbl_tag.insert("video_1", 1, 3);
            tbl_tag.insert("video_2", 2, 1);
            tbl_tag.insert("video_2", 2, 2);
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        try {
            size_t category_id;
            std::vector<size_t> tag_ids;
            odb::transaction mtx(mql->begin());
            vp_data::VideoCategoryTagData tbl_tag(mtx);
            tbl_tag.getCategoryTags("video_1", category_id, tag_ids);
            for (auto &tag_id : tag_ids) {
                std::cout << "category_id: " << category_id << ", tag_id: " << tag_id << std::endl;
            }
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        std::cout << "按回车删除视频分类标签" << std::endl;
        getchar();
        try {
            odb::transaction mtx(mql->begin());
            vp_data::VideoCategoryTagData tbl_tag(mtx);
            tbl_tag.remove("video_1");
            tbl_tag.remove("video_2");
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    return 0;
}
