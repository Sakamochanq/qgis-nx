#pragma once

#include <switch.h>
#include <array>

class JoyConLedController {
public:
    void Start();
    void Update();
    void Stop();

private:
    bool ApplyOnPattern(const s32 index);

    bool service_initialized = false;
    bool active = false;
    s32 pad_count = 0;
    std::array<HidsysUniquePadId, 2> pad_ids{};
    std::array<bool, 2> uses_timeout{};
    u64 last_refresh_ticks = 0;
};
