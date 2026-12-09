#include <video_search.h>

const std::string url = "http://elastic:123456@192.168.77.151:9200/";
int main() {
    ms_scaff::log::log_init();
    std::vector<std::string> hosts = {url};
    auto client = std::make_shared<ms_scaff::elastic::ESClient>(hosts);
    vp_data::VideoSearchData::init(client);
    vp_data::VideoSearchData vsd(client);

    {
        // 1.新增视频信息
        // vsd.insert("video_1", "哈气的耄耋", "哈气的耄耋会喵喵叫", true);
        // vsd.insert("video_2", "温顺的小猫", "温顺的小猫也会喵喵叫", true);
        // vsd.insert("video_3", "凶猛的老虎", "凶猛的老虎也会喵喵叫", true);
        // vsd.insert("video_4", "迅捷的猎豹", "迅捷的猎豹也会喵喵叫", true);
        // vsd.insert("video_5", "路边的野狗", "路边的野狗会汪汪叫", true);
        // vsd.insert("video_6", "凶狠的恶狼", "凶狠的恶狼会汪汪叫", true);
        // vsd.insert("video_7", "肥肥的小猪", "肥肥的小猪只会哼哼叫", true);
    }
    {
        // 2. 搜索视频信息
        auto ret = vsd.search("喵喵", 0, 10);
        for (auto &item : ret) {
            std::cout << item << std::endl;
        }
    }
    {
        // 3. 更新视频信息
        vsd.update("video_4", "迅捷的猎豹", "迅捷的猎豹也会喵喵叫", false);
        // 搜索视频信息
        std::cout << "-----------------" << std::endl;
        auto ret = vsd.search("喵喵", 0, 10);
        for (auto &item : ret) {
            std::cout << item << std::endl;
        }
    }
    {
        // 4. 删除视频信息
        // vsd.remove("video_7");
    }
    {
        // 5. 删除索引
        vsd.remove();
    }

    return 0;
}