#include "svc_data.h"

namespace svc_video {

SvcData::SvcData(const ms_scaff::odb::mysql_settings &ms,
                 const ms_scaff::redis::redis_settings &rs,
                 ms_scaff::elastic::ESClient::ptr &es_client,
                 ms_scaff::mq::MQClient::ptr &mq_client,
                 const ms_scaff::mq::declare_settings &delete_cache_settings,
                 const ms_scaff::mq::declare_settings &cache_to_db_settings,
                 ms_scaff::mq::Publisher::ptr &del_file_publisher,
                 ms_scaff::mq::Publisher::ptr &transcode_publisher)
    : _mql(ms_scaff::odb::DBFactory::mysql(ms)),
      _redis(ms_scaff::redis::RedisFactory::create(rs)),
      _es_client(es_client),
      _delete_cache_sync(std::make_shared<CacheDelete>(mq_client, *_redis, delete_cache_settings)),
      _cache_to_db_sync(std::make_shared<CacheToDB>(_mql, _redis, _delete_cache_sync, mq_client, cache_to_db_settings)),
      _del_file_publisher(del_file_publisher),
      _transcode_publisher(transcode_publisher) {}

std::string SvcData::getSessionUser(const std::string &ssid, odb::transaction &mtx, sw::redis::Transaction &rtx) {
    try {
        vp_data::SessionData sd(mtx, rtx, _delete_cache_sync);
        auto ss = sd.selectBySid(ssid);
        if (ss == nullptr) {
            ERR("会话不存在:{}", ssid);
            throw vp_error::VpException(vp_error::VpError::SESSION_INVALID);
        }
        if (!ss->user_id()) {
            ERR("用户未登录");
            throw vp_error::VpException(vp_error::VpError::SESSION_NOT_LOGIN);
        }
        return ss->user_id().get();
    } catch (const vp_error::VpException &e) {
        throw;
    }
}

void SvcData::newVideo(const std::string &ssid, const api_message::NewVideoInfo &info) {
    try {
        // 1.通过会话ID获取用户ID
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        std::string uploader_uid = getSessionUser(ssid, mtx, rtx);

        // 2.构造视频元信息对象，初始化视频状态为转码中
        std::string video_id = ms_scaff::util::RANDOM::code();
        vp_data::Video video;
        video.set_video_id(video_id);
        video.set_uploader_uid(uploader_uid);
        video.set_title(info.videotitle());
        video.set_summary(info.videodesc());
        video.set_cover_fid(info.photofileid());
        video.set_video_fid(info.videofileid());
        video.set_duration((size_t)info.duration());
        // 3.向数据库中新增视频元信息、视频分类标签信息
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        vd.insert(video);
        vp_data::VideoCategoryTagData vctd(mtx);
        for (int i = 0; i < info.videotag_size(); i++) {
            vctd.insert(video_id, info.videotype(), info.videotag(i));
        }
        // 4.向消息队列中发送视频转码任务
        api_message::HLSTranscodeMsg msg;
        msg.add_video_id(video_id);
        _transcode_publisher->publish(msg.SerializeAsString());
        // 5.提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("新增视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("新增视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::delVideo(const std::string &ssid, const std::string &video_id) {
    try {
        // 1.通过会话ID获取用户ID
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        std::string uploader_uid = getSessionUser(ssid, mtx, rtx);

        // 2. 通过视频ID,获取视频信息 (比对当前用户是否为视频上传者)
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.get(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        if (video->uploader_uid() != uploader_uid) {
            ERR("用户不是视频上传者");
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        // 3. 删除视频元信息
        vp_data::VideoCategoryTagData vctd(mtx);
        vd.remove(video_id);
        // 4. 删除视频点赞信息
        vp_data::VideoLikeData vlld(mtx);
        vlld.remove(video_id);
        // 5. 删除视频弹幕信息
        vp_data::BarrageData vbd(mtx);
        vbd.remove(video_id);
        // 6. 发布删除视频文件,视频封面文件消息
        api_message::DeleteFileMsg del_msg_msg;
        del_msg_msg.add_file_id(video->video_fid());
        del_msg_msg.add_file_id(video->cover_fid());
        _del_file_publisher->publish(del_msg_msg.SerializeAsString());
        // 7. 获取视频分类标签信息
        size_t category;
        std::vector<size_t> tags;
        vctd.getCategoryTags(video_id, category, tags);
        // 8. 删除视频分类标签信息
        vctd.remove(video_id);
        // 9. 同步视频列表缓存
        vp_data::VideoIDListData vdld(mtx, rtx, _delete_cache_sync);
        vdld.syncPageListCache(video_id, uploader_uid, category, tags);
        // 10. 提交事务
        mtx.commit();
        // 11. 一切正常,再删除搜索引擎中视频信息,避免数据库事务失败回滚导致的不一致
        vp_data::VideoSearchData vsd(_es_client);
        vsd.remove(video_id);
    } catch (const vp_error::VpException &e) {
        ERR("删除视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("删除视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
bool SvcData::judgeLike(const std::string &ssid, const std::string &video_id) {
    try {
        // 1.通过会话ID获取用户ID
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        std::string uid = getSessionUser(ssid, mtx, rtx);
        // 2. 通过视频ID,获取视频点赞信息,比对当前用户是否点赞
        vp_data::VideoLikeData vld(mtx);
        bool is_like = vld.judge(video_id, uid);
        // 3. 提交事务
        mtx.commit();
        return is_like;
    } catch (const vp_error::VpException &e) {
        ERR("判断是否点赞失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("判断是否点赞失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::likeVideo(const std::string &ssid, const std::string &video_id) {
    try {
        // 1.通过会话ID获取用户ID
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        std::string cur_uid = getSessionUser(ssid, mtx, rtx);
        // 2. 通过视频ID,获取视频点赞信息,比对当前用户是否点赞
        vp_data::VideoLikeData vld(mtx);
        bool is_like = vld.judge(video_id, cur_uid);
        // 3. 未点赞,新增点赞信息 ; 已点赞,删除点赞信息
        if (!is_like) {
            vld.insert(cur_uid, video_id);
        } else {
            vld.cancel(cur_uid, video_id);
        }
        // 4. 更新缓存中视频点赞量，以及对应用户视频点赞量
        // 4.1 更新视频点赞量
        vp_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
        vcd.updateVideoLikeCount(video_id, is_like ? -1 : 1);
        // 4.2 获取视频上传者uid
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.get(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        std::string uploader_uid = video->uploader_uid();
        // 4.3 更新视频上传者点赞量
        vp_data::UserStatisticData usd(mtx, rtx);
        usd.updateLikeCount(uploader_uid, is_like ? -1 : 1);
        // 5. 提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("点赞视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("点赞视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::playVideo(const std::string &video_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过视频ID,获取视频元信息
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.get(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        std::string uploader_uid = video->uploader_uid();
        // 2. 更新视频播放量
        vp_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
        vcd.updateVideoPlayCount(video_id, 1);
        // 3.更新视频上传者播放量
        vp_data::UserStatisticData usd(mtx, rtx);
        usd.updatePlayCount(uploader_uid, 1);
        mtx.commit();

    } catch (const vp_error::VpException &e) {
        ERR("播放视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("播放视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::newBarrage(const std::string &ssid, const api_message::BarrageInfo &info) {
    try {
        // 1. 通过会话ID获取用户ID
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        std::string uid = getSessionUser(ssid, mtx, rtx);
        // 2. 构造弹幕元信息
        std::string barrage_id = ms_scaff::util::RANDOM::code();
        vp_data::Barrage barrage;
        barrage.set_user_id(uid);
        barrage.set_video_id(info.videoid());
        barrage.set_barrage_id(barrage_id);
        barrage.set_content(info.barragecontent());
        barrage.set_time(info.barragetime());
        // 3. 新增弹幕信息
        vp_data::BarrageData bd(mtx);
        bd.insert(barrage);
        // 4. 提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("新增弹幕失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("新增弹幕失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
std::vector<api_message::BarrageInfo> SvcData::getBarrage(const std::string &video_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过视频ID,获取视频弹幕信息
        vp_data::BarrageData bd(mtx);
        auto barrages = bd.list(video_id);
        // 2. 转换为API消息
        std::vector<api_message::BarrageInfo> infos;
        for (auto barrage : barrages) {
            api_message::BarrageInfo info;
            info.set_barrageid(barrage->barrage_id());
            info.set_videoid(barrage->video_id());
            info.set_userid(barrage->user_id());
            info.set_barragecontent(barrage->content());
            info.set_barragetime(barrage->time());
            infos.push_back(info);
        }
        return infos;
    } catch (const vp_error::VpException &e) {
        ERR("获取弹幕列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取弹幕列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::checkVideo(const std::string &ssid, const std::string &video_id, bool is_pass) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过会话ID获取用户ID
        std::string cur_uid = getSessionUser(ssid, mtx, rtx);
        // 2. 检查用户权限
        vp_data::UserIdentifyRoleData uird(mtx, rtx, _delete_cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _delete_cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        // 3. 通过视频ID,获取视频元信息
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.get(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        // 4. 更新视频状态
        video->set_status(is_pass ? vp_data::VideoStatus::ONLINE : vp_data::VideoStatus::REJECT);
        video->set_auditor_uid(cur_uid);
        vd.update(video);
        // 5. 若审核通过,向ES新增视频信息
        if (is_pass) {
            vp_data::VideoSearchData vsd(_es_client);
            vsd.insert(video_id, video->title(), video->summary() ? video->summary().get() : "", true);

            vp_data::VideoCategoryTagData vctd(mtx);
            size_t category;
            std::vector<size_t> tags;
            vctd.getCategoryTags(video_id, category, tags);
            vp_data::VideoIDListData vdld(mtx, rtx, _delete_cache_sync);
            vdld.syncPageListCache(video_id, video->uploader_uid(), category, tags);
        }
        // 6. 提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("检查视频状态失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("检查视频状态失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::onlineVideo(const std::string &ssid, const std::string &video_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过会话ID获取用户ID
        std::string cur_uid = getSessionUser(ssid, mtx, rtx);
        // 2. 检查用户权限
        vp_data::UserIdentifyRoleData uird(mtx, rtx, _delete_cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _delete_cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        // 3. 通过视频ID,获取视频元信息
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.get(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        // 4. 更新视频状态
        video->set_status(vp_data::VideoStatus::ONLINE);
        video->set_auditor_uid(cur_uid);
        vd.update(video);
        // 5. 在ES中设置视频为可见状态
        vp_data::VideoSearchData vsd(_es_client);
        vsd.insert(video_id, video->title(), video->summary() ? video->summary().get() : "", true);
        // 6. 获取视频分类和标签,同步视频列表缓存
        vp_data::VideoCategoryTagData vctd(mtx);
        size_t category;
        std::vector<size_t> tags;
        vctd.getCategoryTags(video_id, category, tags);
        vp_data::VideoIDListData vdld(mtx, rtx, _delete_cache_sync);
        vdld.syncPageListCache(video_id, video->uploader_uid(), category, tags);
        // 7. 提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("上架视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("上架视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
void SvcData::offlineVideo(const std::string &ssid, const std::string &video_id) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过会话ID获取用户ID
        std::string cur_uid = getSessionUser(ssid, mtx, rtx);
        // 2. 检查用户权限
        vp_data::UserIdentifyRoleData uird(mtx, rtx, _delete_cache_sync);
        if (!uird.hasIdentify(cur_uid, vp_data::IdentifyType::ADMIN)) {
            ERR("当前用户未获得管理员权限:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        vp_data::UserData ud(mtx, rtx, _delete_cache_sync);
        if (!ud.isEnable(cur_uid)) {
            ERR("当前用户处于禁用状态:{}", cur_uid);
            throw vp_error::VpException(vp_error::VpError::PERMISSION_DENIED);
        }
        // 3. 通过视频ID,获取视频元信息
        vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
        auto video = vd.getFromDb(video_id);
        if (video == nullptr) {
            ERR("视频不存在:{}", video_id);
            throw vp_error::VpException(vp_error::VpError::VIDEO_NOT_FOUND);
        }
        // 4. 更新视频状态
        video->set_status(vp_data::VideoStatus::OFFLINE);
        video->set_auditor_uid(cur_uid);
        vd.update(video);
        // 5. 在ES中设置视频为不可见状态
        vp_data::VideoSearchData vsd(_es_client);
        vsd.insert(video_id, video->title(), video->summary() ? video->summary().get() : "", false);
        // 6. 获取视频分类和标签,同步视频列表缓存
        vp_data::VideoCategoryTagData vctd(mtx);
        size_t category;
        std::vector<size_t> tags;
        vctd.getCategoryTags(video_id, category, tags);
        vp_data::VideoIDListData vdld(mtx, rtx, _delete_cache_sync);
        vdld.syncPageListCache(video_id, video->uploader_uid(), category, tags);
        // 7. 提交事务
        mtx.commit();
    } catch (const vp_error::VpException &e) {
        ERR("下架视频失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("下架视频失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
std::vector<api_message::VideoInfo> SvcData::getVideoInfoList(const std::vector<std::string> &video_ids, odb::transaction &mtx, sw::redis::Transaction &rtx, const std::string &dst_uid) {
    // 根据视频ID列表,获取视频元信息列表
    vp_data::VideoData vd(mtx, rtx, _delete_cache_sync);
    auto video_list = vd.list(video_ids);
    std::vector<api_message::VideoInfo> result;
    vp_data::UserData ud(mtx, rtx, _delete_cache_sync);
    std::unordered_set<std::string> user_ids;
    if (dst_uid.empty()) {
        for (auto &vid : video_ids) {
            auto it = video_list.find(vid);
            if (it == video_list.end()) continue;
            user_ids.insert(it->second->uploader_uid());
        }
    } else {
        user_ids.insert(dst_uid);
    }
    auto user_list = ud.getListById(user_ids);

    for (auto &vid : video_ids) {

        if (video_list.find(vid) == video_list.end()) {
            WRN("未找到视频信息:{}", vid);
            continue;
        }
        std::string uid = video_list[vid]->uploader_uid();
        if (user_list.find(uid) == user_list.end()) {
            WRN("未找到用户信息:{}", uid);
            continue;
        }

        // 5. 根据视频ID,获取视频统计信息
        vp_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
        auto count = vcd.getCount(vid);
        if (count == nullptr) {
            WRN("未找到视频统计信息:{}", vid);
            continue;
        }
        // 6. 获取视频分类标签
        vp_data::VideoCategoryTagData vctd(mtx);
        size_t category_id = 0;
        std::vector<size_t> tag_ids;
        vctd.getCategoryTags(vid, category_id, tag_ids);

        // 7. 构建视频元信息
        api_message::VideoInfo videoInfo;
        videoInfo.set_videoid(vid);
        videoInfo.set_userid(uid);
        videoInfo.set_nickname(user_list[uid]->nickname());
        if (user_list[uid]->avatar()) videoInfo.set_useravatarid(user_list[uid]->avatar().get());
        videoInfo.set_videotype(category_id);
        for (auto &tag_id : tag_ids)
            videoInfo.add_videotag(tag_id);
        videoInfo.set_videofileid(video_list[vid]->video_fid());
        videoInfo.set_photofileid(video_list[vid]->cover_fid());
        videoInfo.set_playcount(count->play_count);
        videoInfo.set_likecount(count->like_count);
        videoInfo.set_videosize(video_list[vid]->size());
        videoInfo.set_videoduration(video_list[vid]->duration());
        videoInfo.set_videotitle(video_list[vid]->title());
        videoInfo.set_videodesc(video_list[vid]->summary() ? video_list[vid]->summary().get() : "");
        videoInfo.set_videostatus((int32_t)video_list[vid]->status());
        videoInfo.set_videouptime(boost::posix_time::to_simple_string(video_list[vid]->upload_time()));

        result.push_back(videoInfo);
    }
    return result;
}
std::vector<api_message::VideoInfo> SvcData::getUserPageList(const std::string &ssid, const std::optional<std::string> uid, size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 1. 通过会话ID获取用户ID
        std::string cur_uid = getSessionUser(ssid, mtx, rtx);
        std::string dst_uid = uid ? *uid : cur_uid;
        // 2. 获取用户视频列表
        vp_data::VideoIDListData vidl(mtx, rtx, _delete_cache_sync);
        auto video_ids = vidl.getUserPageList(dst_uid, page, size);
        auto result = getVideoInfoList(video_ids, mtx, rtx, dst_uid);
        mtx.commit();
        return result;
    } catch (const vp_error::VpException &e) {
        ERR("获取用户视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取用户视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

std::vector<api_message::VideoInfo> SvcData::getMainPageList(size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取首页视频ID列表
        vp_data::VideoIDListData vidl(mtx, rtx, _delete_cache_sync);
        auto video_ids = vidl.getMainPageList(page, size);
        auto result = getVideoInfoList(video_ids, mtx, rtx);
        mtx.commit();
        return result;
    } catch (const vp_error::VpException &e) {
        ERR("获取首页视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取首页视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
std::vector<api_message::VideoInfo> SvcData::getCategoryPageList(size_t category_id, size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取分类视频ID列表
        vp_data::VideoIDListData vidl(mtx, rtx, _delete_cache_sync);
        auto video_ids = vidl.getCategoryPageList(category_id, page, size);
        auto result = getVideoInfoList(video_ids, mtx, rtx);
        mtx.commit();
        return result;
    } catch (const vp_error::VpException &e) {
        ERR("获取分类视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取分类视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
std::vector<api_message::VideoInfo> SvcData::getTagPageList(size_t tag_id, size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取标签视频ID列表
        vp_data::VideoIDListData vidl(mtx, rtx, _delete_cache_sync);
        auto video_ids = vidl.getTagPageList(tag_id, page, size);
        auto result = getVideoInfoList(video_ids, mtx, rtx);
        mtx.commit();
        return result;
    } catch (const vp_error::VpException &e) {
        ERR("获取标签视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取标签视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}
std::vector<api_message::VideoInfo> SvcData::getSearchPageList(const std::string &search_key, size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取搜索视频ID列表
        vp_data::VideoSearchData vidl(_es_client);
        auto video_ids = vidl.search(search_key, page, size);
        auto result = getVideoInfoList(video_ids, mtx, rtx);
        mtx.commit();
        return result;
    } catch (const vp_error::VpException &e) {
        ERR("获取搜索视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取搜索视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

std::pair<size_t, std::vector<api_message::VideoInfo>> SvcData::getStatusVideoList(vp_data::VideoStatus status, size_t page, size_t size) {
    try {
        odb::transaction mtx(_mql->begin());
        auto rtx = _redis->transaction(false, false);
        // 获取指定状态视频ID列表
        vp_data::VideoIDListData vidl(mtx, rtx, _delete_cache_sync);
        auto video_list = vidl.getStatusVideoList(status, page, size);

        std::vector<api_message::VideoInfo> result;
        vp_data::UserData ud(mtx, rtx, _delete_cache_sync);
        std::unordered_set<std::string> user_ids;
        for (auto &video : video_list->videos) {
            user_ids.insert(video->uploader_uid());
            if (video->auditor_uid()) user_ids.insert(video->auditor_uid().get());
        }

        auto user_list = ud.getListById(user_ids);

        for (auto &video : video_list->videos) {

            vp_data::User::ptr uploader_user = nullptr, auditor_user = nullptr;
            std::string uid = video->uploader_uid();
            if (user_list.find(uid) == user_list.end()) {
                WRN("未找到上传用户信息:{}", uid);
                continue;
            }
            uploader_user = user_list[uid];
            std::string auditor_uid;
            if (video->auditor_uid()) {
                auditor_uid = video->auditor_uid().get();
                if (user_list.find(auditor_uid) == user_list.end()) {
                    WRN("未找到审核用户信息:{}", auditor_uid);
                    continue;
                }
                auditor_user = user_list[auditor_uid];
            }

            std::string vid = video->video_id();
            // 5. 获取视频统计信息
            vp_data::VideoCountData vcd(mtx, rtx, _cache_to_db_sync);
            auto count = vcd.getCount(vid);
            if (count == nullptr) {
                WRN("未找到视频统计信息:{}", vid);
                continue;
            }
            // 6. 获取视频分类标签
            vp_data::VideoCategoryTagData vctd(mtx);
            size_t category_id = 0;
            std::vector<size_t> tag_ids;
            vctd.getCategoryTags(vid, category_id, tag_ids);

            // 7. 构建视频元信息
            api_message::VideoInfo videoInfo;
            videoInfo.set_videoid(vid);
            videoInfo.set_userid(uid);
            videoInfo.set_nickname(uploader_user->nickname());
            if (uploader_user->avatar()) videoInfo.set_useravatarid(uploader_user->avatar().get());
            videoInfo.set_videotype(category_id);
            for (auto &tag_id : tag_ids)
                videoInfo.add_videotag(tag_id);
            videoInfo.set_playcount(count->play_count);
            videoInfo.set_likecount(count->like_count);
            videoInfo.set_videofileid(video->video_fid());
            videoInfo.set_photofileid(video->cover_fid());
            videoInfo.set_videosize(video->size());
            videoInfo.set_videoduration(video->duration());
            videoInfo.set_videotitle(video->title());
            videoInfo.set_videodesc(video->summary() ? video->summary().get() : "");
            videoInfo.set_videostatus((int32_t)video->status());
            videoInfo.set_videouptime(boost::posix_time::to_simple_string(video->upload_time()));
            if (video->auditor_uid()) {
                videoInfo.set_checkerid(auditor_uid);
                if (auditor_user->bakname()) videoInfo.set_checkername(auditor_user->bakname().get());
                if (auditor_user->avatar()) videoInfo.set_checkeravatar(auditor_user->avatar().get());
            }
            result.push_back(videoInfo);
        }
        mtx.commit();
        return {video_list->total, result};
    } catch (const vp_error::VpException &e) {
        ERR("获取指定状态视频列表失败: {}", e.what());
        throw;
    } catch (const std::exception &e) {
        ERR("获取指定状态视频列表失败: {}", e.what());
        throw vp_error::VpException(vp_error::VpError::SERVER_ERROR);
    }
}

} // namespace svc_video