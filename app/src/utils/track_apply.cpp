#include "utils/track_apply.hpp"

#include <fmt/format.h>

#include "view/mpv_core.hpp"

namespace trackapply {

namespace {

/// The part every caller means: the file being played. Multi-part items are played
/// part by part, so the first part is the one the streams belong to.
const media::Part* firstPart(const media::Media& m) { return m.parts.empty() ? nullptr : &m.parts.front(); }

std::string langOf(const media::Stream& s) { return s.languageTag.empty() ? s.language : s.languageTag; }

/// Ordinal of `s` among the same-language streams of the same file: what makes "the
/// second Chinese track" reproducible on an episode whose titles differ slightly.
/// Identity is the container index (unique per source), not the address — the caller
/// may pass a stream from a copy of the list.
int nthOfStream(const media::Media& m, int streamType, const media::Stream& s) {
    const media::Part* part = firstPart(m);
    if (!part) return 0;
    const std::string lang = trackpref::normLang(langOf(s));
    int nth = 0;
    for (const auto& other : part->streams) {
        if (other.streamType != streamType) continue;
        const bool same = (s.index >= 0 && other.index == s.index) || (&other == &s);
        if (same) return nth;
        if (trackpref::normLang(langOf(other)) == lang) nth++;
    }
    return 0;
}

}  // namespace

std::vector<trackpref::Stream> streamsOf(const media::Media& m, int streamType) {
    std::vector<trackpref::Stream> out;
    const media::Part* part = firstPart(m);
    if (!part) return out;
    for (const auto& s : part->streams) {
        if (s.streamType != streamType) continue;
        trackpref::Stream t;
        t.lang = langOf(s);
        t.title = s.displayTitle;
        t.channels = s.channels;
        out.push_back(std::move(t));
    }
    return out;
}

const media::Stream* streamAt(const media::Media& m, int streamType, int index) {
    const media::Part* part = firstPart(m);
    if (!part || index < 0) return nullptr;
    int seen = 0;
    for (const auto& s : part->streams) {
        if (s.streamType != streamType) continue;
        if (seen == index) return &s;
        seen++;
    }
    return nullptr;
}

const media::Stream* streamForFileIndex(const media::Media& m, int streamType, int64_t fileIndex) {
    const media::Part* part = firstPart(m);
    if (!part || fileIndex < 0) return nullptr;
    for (const auto& s : part->streams) {
        if (s.streamType != streamType) continue;
        // `index` is the container position for both Jellyfin/Emby (Index) and Plex
        // (its own 0-based stream index); -1 when the backend did not say.
        if (s.index == fileIndex) return &s;
    }
    return nullptr;
}

int64_t mpvTrackForFileIndex(int64_t fileIndex) {
    if (fileIndex < 0) return 0;
    auto& mpv = MPVCore::instance();
    const int64_t count = mpv.getInt("track-list/count");
    for (int64_t n = 0; n < count; n++) {
        const std::string prefix = fmt::format("track-list/{}", n);
        if (mpv.getInt(prefix + "/ff-index") != fileIndex) continue;
        const int64_t id = mpv.getInt(prefix + "/id");
        if (id > 0) return id;
    }
    return 0;
}

int64_t fileIndexOfMpvTrack(int64_t mpvId) {
    if (mpvId <= 0) return -1;
    auto& mpv = MPVCore::instance();
    const int64_t count = mpv.getInt("track-list/count");
    for (int64_t n = 0; n < count; n++) {
        const std::string prefix = fmt::format("track-list/{}", n);
        if (mpv.getInt(prefix + "/id") != mpvId) continue;
        return mpv.getInt(prefix + "/ff-index");
    }
    return -1;
}

int64_t mpvTrackForPick(const trackpref::Pick& pick, int streamType) {
    const char* want = streamType == media::streamTypeSubtitle ? "sub" : "audio";
    auto& mpv = MPVCore::instance();
    const int64_t count = mpv.getInt("track-list/count");

    // The matcher works on a list, so describe what mpv currently offers and let it
    // decide; the ids travel in the same order.
    std::vector<trackpref::Stream> streams;
    std::vector<int64_t> ids;
    for (int64_t n = 0; n < count; n++) {
        const std::string prefix = fmt::format("track-list/{}", n);
        if (mpv.getString(prefix + "/type") != want) continue;
        trackpref::Stream t;
        t.lang = mpv.getString(prefix + "/lang");
        t.title = mpv.getString(prefix + "/title");
        if (t.title.empty()) t.title = t.lang;
        streams.push_back(std::move(t));
        ids.push_back(mpv.getInt(prefix + "/id"));
    }

    const int idx = trackpref::matchIndex(pick, streams);
    if (idx < 0 || idx >= int(ids.size())) return 0;
    return ids[size_t(idx)];
}

trackpref::Pick pickForStream(const media::Media& m, int streamType, const media::Stream& s) {
    return trackpref::pickOf(trackpref::Stream{langOf(s), s.displayTitle, s.channels}, nthOfStream(m, streamType, s));
}

trackpref::Pick pickForMpvTrack(const media::Media& m, int streamType, int64_t mpvId) {
    if (mpvId <= 0) return {};
    if (const media::Stream* s = streamForFileIndex(m, streamType, fileIndexOfMpvTrack(mpvId)))
        return pickForStream(m, streamType, *s);

    // No container index: a subtitle added with `sub-add`, or a transcode where the
    // file is the server's own output. Fall back to what mpv was told the track is.
    auto& mpv = MPVCore::instance();
    const int64_t count = mpv.getInt("track-list/count");
    for (int64_t n = 0; n < count; n++) {
        const std::string prefix = fmt::format("track-list/{}", n);
        if (mpv.getInt(prefix + "/id") != mpvId) continue;
        trackpref::Stream t;
        t.lang = mpv.getString(prefix + "/lang");
        t.title = mpv.getString(prefix + "/title");
        if (t.title.empty()) t.title = t.lang;
        return trackpref::pickOf(t, 0);
    }
    return {};
}

}  // namespace trackapply
