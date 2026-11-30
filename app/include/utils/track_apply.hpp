/*
    SMCA — the bridge between "what mpv is playing" and "what the server called that
    stream", for remembering audio/subtitle choices.

    Three id spaces meet here and they are NOT interchangeable:
      - media::Stream::id     what the backend expects (Jellyfin/Emby: the file's
                              stream Index; Plex: the Plex stream id) — the transcode
                              path (`AudioStreamIndex` / `audioStreamID`) needs this;
      - media::Stream::index  the stream's position in the container — the only thing
                              that can be matched against mpv's `ff-index` for a
                              direct play;
      - mpv's `track-list/N/id` — mpv's own numbering, which also covers subtitles
                              added with `sub-add` (those have no ff-index).
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "api/media/types.hpp"
#include "utils/track_pref.hpp"

namespace trackapply {

/// The streams of `m` of one type (media::streamTypeAudio / streamTypeSubtitle),
/// in file order — the order `matchIndex()` returns positions in.
std::vector<trackpref::Stream> streamsOf(const media::Media& m, int streamType);

/// The server stream behind a position returned by `trackpref::matchIndex()`.
const media::Stream* streamAt(const media::Media& m, int streamType, int index);

/// Label for menus: the file's own track name ("粤语"), else the language endonym
/// ("中文"), plus " · EAC3 5.1" when the server reports a codec/layout. Never the
/// bare server `displayTitle` unless there is nothing else — that one reads
/// "Chinese EAC3 stereo" whatever the console's language is.
std::string labelOf(const media::Stream& s);

/// The same without the codec/layout suffix: what identifies the track. Use this as
/// an mpv track title (`sub-add`) and when building a remembered pick, so the two
/// sides compare equal.
std::string nameOf(const media::Stream& s);

/// The media::Stream a direct-play file's `ff-index` belongs to, or nullptr.
const media::Stream* streamForFileIndex(const media::Media& m, int streamType, int64_t fileIndex);

/// mpv's track id for the container stream at `fileIndex` (0 when mpv reports no
/// such track — e.g. a transcode, where the file is the server's HLS output).
int64_t mpvTrackForFileIndex(int64_t fileIndex);

/// The container stream index behind mpv's track `mpvId`, or -1 when mpv does not
/// expose one (sub-add'ed subtitles).
int64_t fileIndexOfMpvTrack(int64_t mpvId);

/// mpv's track id whose own language/title matches the pick, for tracks mpv created
/// itself (`sub-add`ed subtitles carry no container index). 0 when nothing matches.
int64_t mpvTrackForPick(const trackpref::Pick& pick, int streamType);

/// Builds the pick for an mpv track: the server stream it belongs to when the file
/// index matches one, otherwise the track's own language/title as mpv reports them.
/// `nth` is filled from the stream list so a later file with several tracks of the
/// same language can still land on this one.
trackpref::Pick pickForMpvTrack(const media::Media& m, int streamType, int64_t mpvId);

/// The pick for a server stream (transcode path, or a detail-page choice).
trackpref::Pick pickForStream(const media::Media& m, int streamType, const media::Stream& s);

}  // namespace trackapply
