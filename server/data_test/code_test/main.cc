#include <verify_code.h>
#include <common/error.h>
#include <microservice_scaffold/mq.h>

int main() {
    ms_scaff::log::log_init();
    const std::string url = "amqp://admin:123456@192.168.77.151:5672/";
    auto mq_client = ms_scaff::mq::MQFactory::create<ms_scaff::mq::MQClient>(url);

    ms_scaff::redis::redis_settings redis_settings = {.host = "192.168.77.151", .passwd = "123456", .connection_pool_size = 5};
    auto redis = ms_scaff::redis::RedisFactory::create(redis_settings);

    {
        try {
            auto rtx = redis->transaction(false, false);
            vp_data::VerifyCodeData tbl_code(rtx);
            tbl_code.insert("code_id_1", "session_id_1", "5578");
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        try {
            auto rtx = redis->transaction(false, false);
            vp_data::VerifyCodeData tbl_code(rtx);
            auto code = tbl_code.get("code_id_1");
            if (code) {
                std::cout << "code: " << code->code << std::endl;
            }
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    {
        try {
            auto rtx = redis->transaction(false, false);
            vp_data::VerifyCodeData tbl_code(rtx);
            std::cout << "按回车删除..." << std::endl;
            getchar();
            tbl_code.remove("code_id_1");
        } catch (const vp_error::VpException &e) {
            std::cerr << e.what() << std::endl;
        }
    }
    return 0;
}
