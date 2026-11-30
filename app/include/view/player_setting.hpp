//
// Created by fang on 2023/3/4.
//

#pragma once

#include <borealis.hpp>
#include <api/plex/types.hpp>

class ButtonClose;
class VideoView;

class PlayerSetting : public brls::Box {
public:
    explicit PlayerSetting(VideoView* video);
    ~PlayerSetting() override;

    bool isTranslucent() override { return true; }

    View* getDefaultFocus() override { return this->settings->getDefaultFocus(); }

    /// Plex Stream IDs selected for the transcoder (0 = none)
    inline static int64_t selectedSubtitle = 0;
    inline static int64_t selectedAudio = 0;

    /// Direct-access OSD pickers (subtitle/audio buttons). `src` carries the
    /// Plex Media for transcode-side stream selection; nullptr (local
    /// downloads) falls back to the embedded mpv tracks only. The subtitle
    /// picker also exposes a sync (sub-delay) offset.
    ///
    /// `key`/`title` are the per-title scope the choice is remembered under (the
    /// show, for an episode) — empty in a context without a server title, which
    /// simply means "do not remember".
    static void showSubtitleMenu(const plex::Media* src, const std::string& key = {},
        const std::string& title = {});
    static void showAudioMenu(const plex::Media* src, const std::string& key = {}, const std::string& title = {});

    enum class Equalizer {
        BRIGHTNESS,
        CONTRAST,
        SATURATION,
        HUE,
        GAMMA,
    };

private:
    BRLS_BIND(brls::ScrollingFrame, settings, "player/settings");
    BRLS_BIND(brls::Box, cancel, "player/cancel");

    BRLS_BIND(brls::BooleanCell, btnOSDOnToggle, "setting/player/osd_on_toggle");
    BRLS_BIND(brls::SelectorCell, btnSpeed, "setting/video/speed");
    BRLS_BIND(brls::SelectorCell, btnRepeat, "setting/video/repeat");
    BRLS_BIND(brls::SelectorCell, btnVideoMirror, "setting/video/mirror");
    BRLS_BIND(brls::SelectorCell, btnVideoRotation, "setting/video/rotation");
    BRLS_BIND(brls::SelectorCell, btnVideoAspect, "setting/video/aspect");
    // equalizer setting
    BRLS_BIND(brls::RadioCell, btnEqualizerReset, "setting/equalizer/reset");
    BRLS_BIND(brls::SliderCell, btnEqualizerBrightness, "setting/equalizer/brightness");
    BRLS_BIND(brls::SliderCell, btnEqualizerContrast, "setting/equalizer/contrast");
    BRLS_BIND(brls::SliderCell, btnEqualizerSaturation, "setting/equalizer/saturation");
    BRLS_BIND(brls::SliderCell, btnEqualizerGamma, "setting/equalizer/gamma");
    BRLS_BIND(brls::SliderCell, btnEqualizerHue, "setting/equalizer/hue");

    void setupEqualizer(brls::SliderCell* cell, const std::string& title, Equalizer item, double initValue);

    void registerHideBackground(brls::View* view);
};