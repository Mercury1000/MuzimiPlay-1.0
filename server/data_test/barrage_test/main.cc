#include <barrage.h>
#include <common/error.h>

int main() {
    ms_scaff::log::log_init();
    ms_scaff::odb::mysql_settings settings = {.host = "192.168.77.151", .passwd = "123456", .db = "vptest", .connection_pool_size = 5};
    auto mql = ms_scaff::odb::DBFactory::mysql(settings);
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::BarrageData tbl_tag(mtx);
            vp_data::Barrage barrage1("barrage_1", "video_1", "user_1", "我是弹幕1", 3);
            tbl_tag.insert(barrage1);
            vp_data::Barrage barrage2("barrage_2", "video_1", "user_2", "我是弹幕2", 1);
            tbl_tag.insert(barrage2);
            vp_data::Barrage barrage3("barrage_3", "video_1", "user_3", "我是弹幕3", 2);
            tbl_tag.insert(barrage3);

            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        try {
            odb::transaction mtx(mql->begin());
            vp_data::BarrageData tbl_tag(mtx);
            auto barrages = tbl_tag.list("video_1");
            for (auto &barrage : barrages) {
                std::cout << " " << barrage->content() << " " << barrage->time() << std::endl;
            }
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        std::cout << "按回车删除弹幕" << std::endl;
        getchar();
        try {
            odb::transaction mtx(mql->begin());
            vp_data::BarrageData tbl_tag(mtx);
            tbl_tag.remove("video_1");
            mtx.commit();
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    return 0;
}
