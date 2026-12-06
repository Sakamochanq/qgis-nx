#include "JoyConLedController.hpp"

namespace {
    constexpr u64 LedTimeoutNs = 30'000'000'000ULL;
    constexpr u64 LedRefreshIntervalNs = 10'000'000'000ULL;

    HidsysNotificationLedPattern MakeSolidOnPattern() {
        HidsysNotificationLedPattern pattern = {};
        pattern.baseMiniCycleDuration = 0xF;
        pattern.startIntensity = 0xF;
        pattern.miniCycles[0].ledIntensity = 0xF;
        pattern.miniCycles[0].transitionSteps = 0xF;
        pattern.miniCycles[0].finalStepDuration = 0xF;
        return pattern;
    }
}

void JoyConLedController::Start() {
    if (this->service_initialized || R_FAILED(hidsysInitialize())) {
        return;
    }
    this->service_initialized = true;

    const bool handheld = (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld) != 0;
    const HidNpadIdType pad_type = handheld ? HidNpadIdType_Handheld : HidNpadIdType_No1;
    Result result = hidsysGetUniquePadsFromNpad(pad_type, this->pad_ids.data(), this->pad_ids.size(), &this->pad_count);

    if (R_FAILED(result) || this->pad_count <= 0) {
        hidsysExit();
        this->service_initialized = false;
        this->pad_count = 0;
        return;
    }

    if (this->pad_count > static_cast<s32>(this->pad_ids.size())) {
        this->pad_count = this->pad_ids.size();
    }

    this->active = false;
    for (s32 i = 0; i < this->pad_count; i++) {
        if (this->ApplyOnPattern(i)) {
            this->active = true;
        }
    }
    this->last_refresh_ticks = armGetSystemTick();
}

bool JoyConLedController::ApplyOnPattern(const s32 index) {
    const auto pattern = MakeSolidOnPattern();
    const Result timeout_result = hidsysSetNotificationLedPatternWithTimeout(
        &pattern,
        this->pad_ids[index],
        LedTimeoutNs
    );
    if (R_SUCCEEDED(timeout_result)) {
        this->uses_timeout[index] = true;
        return true;
    }

    this->uses_timeout[index] = false;
    return R_SUCCEEDED(hidsysSetNotificationLedPattern(&pattern, this->pad_ids[index]));
}

void JoyConLedController::Update() {
    if (!this->service_initialized || !this->active) {
        return;
    }

    const u64 now = armGetSystemTick();
    if (armTicksToNs(now - this->last_refresh_ticks) < LedRefreshIntervalNs) {
        return;
    }

    for (s32 i = 0; i < this->pad_count; i++) {
        if (this->uses_timeout[i] && !this->ApplyOnPattern(i)) {
            this->uses_timeout[i] = false;
        }
    }
    this->last_refresh_ticks = now;
}

void JoyConLedController::Stop() {
    if (!this->service_initialized) {
        return;
    }

    HidsysNotificationLedPattern off_pattern = {};
    for (s32 i = 0; i < this->pad_count; i++) {
        hidsysSetNotificationLedPattern(&off_pattern, this->pad_ids[i]);
    }
    hidsysExit();
    this->service_initialized = false;
    this->active = false;
    this->pad_count = 0;
}
