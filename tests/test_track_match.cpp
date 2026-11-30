// Standalone logic test — remembering an audio/subtitle choice as a description.
// See utils/track_pref.hpp: the point is that the next episode of a show is another
// file, so a pick has to be matched, and a pick that matches nothing is a normal
// answer (never an error, never a stream number that does not exist).

#include <cstdio>
#include <string>
#include <vector>

#include <utils/track_pref.hpp>

static int failures = 0;
#define CHECK(cond)                                          \
    do {                                                     \
        if (!(cond)) {                                       \
            printf("FAIL: %s (line %d)\n", #cond, __LINE__);  \
            ++failures;                                      \
        }                                                    \
    } while (0)

namespace {

trackpref::Stream s(const char* lang, const char* title, int channels = 0) {
    trackpref::Stream t;
    t.lang = lang;
    t.title = title;
    t.channels = channels;
    return t;
}

}  // namespace

int main() {
    // --- language normalisation ---------------------------------------------
    {
        CHECK(trackpref::normLang("  ZH ") == "zh");
        CHECK(trackpref::normLang("zh-Hans") == "zh-hans");
        CHECK(trackpref::normLang("").empty());
        CHECK(trackpref::normLang("   ").empty());
    }

    // --- the same track, next episode ---------------------------------------
    {
        const std::vector<trackpref::Stream> ep1 = {s("en", "English DTS 5.1", 6), s("zh", "国语 AC3 5.1", 6)};
        const trackpref::Pick pick = trackpref::pickOf(ep1[1], 0);
        CHECK(pick.valid);
        CHECK(!pick.none);

        // same order
        CHECK(trackpref::matchIndex(pick, ep1) == 1);

        // streams reordered: the answer follows the track, not the position
        const std::vector<trackpref::Stream> ep2 = {s("zh", "国语 AC3 5.1", 6), s("en", "English DTS 5.1", 6)};
        CHECK(trackpref::matchIndex(pick, ep2) == 0);

        // re-encoded (channels differ): still the same track
        const std::vector<trackpref::Stream> ep3 = {s("en", "English DTS 5.1", 6), s("zh", "国语 AC3 5.1", 2)};
        CHECK(trackpref::matchIndex(pick, ep3) == 1);
    }

    // --- the title drifted between files ------------------------------------
    {
        const trackpref::Pick pick = trackpref::pickOf(s("zh", "国语 AC3 5.1", 6), 0);
        // one Chinese track, renamed: the language is unambiguous
        const std::vector<trackpref::Stream> renamed = {s("en", "English", 2), s("zh", "Chinese DD+ 5.1", 6)};
        CHECK(trackpref::matchIndex(pick, renamed) == 1);
    }

    // --- two tracks of the same language ------------------------------------
    {
        // picked the second Chinese track: its title is what identifies it
        const std::vector<trackpref::Stream> ep1 = {s("zh", "国语", 2), s("zh", "粤语", 6)};
        const trackpref::Pick pick = trackpref::pickOf(ep1[1], 1);
        CHECK(trackpref::matchIndex(pick, ep1) == 1);

        // next file renames both and flips the order: no title matches, so the
        // ordinal decides — "the second Chinese track" is still the second one
        const std::vector<trackpref::Stream> ep2 = {s("zh", "Cantonese", 6), s("zh", "Mandarin", 2)};
        CHECK(trackpref::matchIndex(pick, ep2) == 1);
    }

    // --- nothing matches: the caller falls back -----------------------------
    {
        const trackpref::Pick pick = trackpref::pickOf(s("ja", "日本語", 2), 0);
        const std::vector<trackpref::Stream> other = {s("en", "English", 6), s("zh", "国语", 6)};
        CHECK(trackpref::matchIndex(pick, other) == -1);  // must NOT pick a stranger
    }

    // --- "no subtitles" and "nothing remembered" are not matches -------------
    {
        trackpref::Pick off;
        off.none = true;
        off.valid = true;
        CHECK(trackpref::matchIndex(off, {s("zh", "简体", 0)}) == -1);

        const trackpref::Pick none;  // invalid
        CHECK(trackpref::matchIndex(none, {s("zh", "简体", 0)}) == -1);
    }

    // --- ordinal of a chosen stream, for building the pick ------------------
    {
        const std::vector<trackpref::Stream> list = {s("en", "English", 2), s("zh", "国语", 6), s("zh", "粤语", 6)};
        CHECK(trackpref::nthOf(list, 0) == 0);
        CHECK(trackpref::nthOf(list, 1) == 0);  // first Chinese
        CHECK(trackpref::nthOf(list, 2) == 1);  // second Chinese
        CHECK(trackpref::nthOf(list, 9) == 0);  // out of range: harmless
    }

    if (failures == 0) printf("test_track_match: ok\n");
    return failures == 0 ? 0 : 1;
}
