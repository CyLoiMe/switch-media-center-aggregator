/*
    SMCA — which audio track / subtitle a title was last played with.

    Stored as a DESCRIPTION, never as a stream number. The next episode of the same
    show is a different file: its streams can be in another order, one language
    fewer, or encoded differently. So a pick carries language + title + channels +
    the ordinal among the same-language tracks, and it is matched against the streams
    of the file that is about to play.

    The failure mode this shape buys: a pick that matches nothing is simply not
    applied (the language preference, then the server default, decides) — never a
    wrong track, and never a playback error from handing a stream number to a file
    that does not have it.

    Pure: no borealis, no AppConfig, no I/O — tests/test_track_match.cpp compiles it
    on the host.
*/

#pragma once

#include <string>
#include <vector>

namespace trackpref {

/// What the user chose. `valid == false` means "nothing remembered".
struct Pick {
    std::string lang;   ///< language tag as the server reports it ("zh", "en", "zh-Hans")
    std::string title;  ///< display title, compared byte for byte
    int channels = 0;   ///< 0 = unknown: matches any channel count
    int nth = 0;        ///< 0-based ordinal among the same-language streams
    /// Subtitles only: the user picked "off". A pick with `none` is valid and means
    /// "the remembered answer is no subtitles".
    bool none = false;
    bool valid = false;
};

/// One stream of the file that is about to play, reduced to what matching needs.
struct Stream {
    std::string lang;
    std::string title;
    int channels = 0;
};

/// Trimmed and lower-cased. That is all the locale knowledge this needs: the server
/// is the one that decides how a language is tagged, and it tags the same language
/// the same way across the episodes of a show.
inline std::string normLang(const std::string& s) {
    size_t first = s.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    size_t last = s.find_last_not_of(" \t");
    std::string out = s.substr(first, last - first + 1);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return out;
}

/// The pick that describes stream `s`, which was the `nth`-th stream (0-based) of the
/// same language among the ones offered.
inline Pick pickOf(const Stream& s, int nth = 0) {
    Pick p;
    p.lang = normLang(s.lang);
    p.title = s.title;
    p.channels = s.channels;
    p.nth = nth < 0 ? 0 : nth;
    p.valid = true;
    return p;
}

/// Index into `streams` that `pick` describes, or -1 when nothing matches. Tiers,
/// strongest first:
///
///   1. same language + same title (a channel count, when both sides know one, must
///      agree — otherwise the title survives a re-encode that changed channels)
///   2. same language, and it is the only one (the title text drifted between files)
///   3. same language at the same ordinal (several of that language, titles differ)
///
/// No match at all is a normal answer: the caller then follows the language
/// preference and finally the server's own default.
inline int matchIndex(const Pick& pick, const std::vector<Stream>& streams, int* nthOfMatch = nullptr) {
    if (!pick.valid || pick.none) return -1;
    const std::string want = normLang(pick.lang);
    if (want.empty()) return -1;

    // 1. language + title
    if (!pick.title.empty()) {
        for (size_t i = 0; i < streams.size(); i++) {
            const Stream& s = streams[i];
            if (normLang(s.lang) != want || s.title != pick.title) continue;
            // An unknown channel count on either side is not a contradiction; two
            // known and different ones are (a stereo downmix of another track).
            if (pick.channels != 0 && s.channels != 0 && s.channels != pick.channels) continue;
            if (nthOfMatch) *nthOfMatch = 0;
            return int(i);
        }
    }

    // 2. the language is unambiguous
    int only = -1;
    int count = 0;
    for (size_t i = 0; i < streams.size(); i++) {
        if (normLang(streams[i].lang) != want) continue;
        only = int(i);
        count++;
    }
    if (count == 1) {
        if (nthOfMatch) *nthOfMatch = 0;
        return only;
    }

    // 3. the same ordinal among that language's streams
    int seen = 0;
    for (size_t i = 0; i < streams.size(); i++) {
        if (normLang(streams[i].lang) != want) continue;
        if (seen == pick.nth) {
            if (nthOfMatch) *nthOfMatch = seen;
            return int(i);
        }
        seen++;
    }
    return -1;
}

/// Ordinal of stream `index` among the same-language streams, for building a pick.
inline int nthOf(const std::vector<Stream>& streams, int index) {
    if (index < 0 || index >= int(streams.size())) return 0;
    const std::string want = normLang(streams[size_t(index)].lang);
    int seen = 0;
    for (int i = 0; i < index; i++)
        if (normLang(streams[size_t(i)].lang) == want) seen++;
    return seen;
}

}  // namespace trackpref
