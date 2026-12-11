#pragma once
#include <video.h>
#include <file.h>
#include <message.pb.h>
#include "data-odb.hxx"

namespace svc_transcode {

class SvcData {
    public:
    using ptr = std::shared_ptr<SvcData>;
    SvcData(const ms_scaff::odb::mysql_settings &ms);
    vp_data::Video::ptr getVideoMeta(const std::string &video_id);
    vp_data::File::ptr getVideoFile(const std::string &video_fid);
    void setVideo(vp_data::Video::ptr &video);
    void setFile(vp_data::File::ptr &file);
    void newFile(vp_data::File &file);

    private:
    std::shared_ptr<odb::database> _mql;
};

} // namespace svc_transcode