#include "verify_code.h"
#include <microservice_scaffold/util.h>
#include <common/error.h>

namespace vp_data {
const size_t VerifyCodeData::_expire_time = 300;
const std::string VerifyCodeData::_cache_prefix = "verify_code_";
const std::string VerifyCodeData::_key_ssid = "sessionId";
const std::string VerifyCodeData::_key_cid = "codeId";
const std::string VerifyCodeData::_key_code = "verifyCode";

VerifyCodeData::VerifyCodeData(const std::shared_ptr<sw::redis::Redis> &redis) : _redis(redis) {}
void VerifyCodeData::insert(const std::string &cid, const std::string &ssid, const std::string &code) {
    try {
        insertToCache(cid, ssid, code);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
void VerifyCodeData::remove(const std::string &cid) {
    try {
        removeFromCache(cid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}
VerifyCode::ptr VerifyCodeData::get(const std::string &cid) {
    try {
        return getFromCache(cid);
    } catch (const vp_error::VpException &e) {
        throw e;
    }
}

void VerifyCodeData::insertToCache(const std::string &cid, const std::string &ssid, const std::string &code) {
    try {
        std::string key = getCacheKey(cid);
        std::map<std::string, std::string> verify_code_data;
        verify_code_data[_key_ssid] = ssid;
        verify_code_data[_key_cid] = cid;
        verify_code_data[_key_code] = code;
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        redis.hmset(key, verify_code_data.begin(), verify_code_data.end());
        redis.expire(key, _expire_time + ms_scaff::util::RANDOM::number(0, _expire_time));
    } catch (const sw::redis::Error &e) {
        ERR("缓存添加验证码失败: cid: {}, ssid: {}, code: {}, error: {}", cid, ssid, code, e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
void VerifyCodeData::removeFromCache(const std::string &cid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(cid);
        redis.del(key);
    } catch (const sw::redis::Error &e) {
        ERR("缓存删除验证码失败: cid: {}, error: {}", cid, e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}
VerifyCode::ptr VerifyCodeData::getFromCache(const std::string &cid) {
    try {
        auto rtx = _redis->transaction(false, false);
        auto redis = rtx.redis();
        std::string key = getCacheKey(cid);
        std::map<std::string, std::string> verify_code_data;
        redis.hgetall(key, std::inserter(verify_code_data, verify_code_data.end()));
        if (verify_code_data.empty()) {
            return nullptr;
        }
        VerifyCode::ptr verify_code = std::make_shared<VerifyCode>();
        verify_code->session_id = verify_code_data[_key_ssid];
        verify_code->code_id = verify_code_data[_key_cid];
        verify_code->code = verify_code_data[_key_code];
        return verify_code;
    } catch (const sw::redis::Error &e) {
        ERR("缓存验证码失败: cid: {}, error: {}", cid, e.what());
        throw vp_error::VpException(vp_error::VpError::REDIS_OP_FAILED);
    }
}

std::string VerifyCodeData::getCacheKey(const std::string &cid) const {
    return _cache_prefix + cid;
}

} // namespace vp_data
