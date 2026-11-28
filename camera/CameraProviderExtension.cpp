/*
 * Copyright (C) 2024 LibreMobileOS Foundation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "CameraProviderExtension.h"

#include <fstream>

#define TORCH_DEFAULT_STRENGTH 55
#define TORCH_MAX_STRENGTH 200

static constexpr const char* kTorchLedPaths[] = {
        "/sys/devices/platform/soc/c440000.qcom,spmi/spmi-0/spmi0-02/c440000.qcom,spmi:qcom,pm8350c@2:qcom,flash_led@ee00/leds/led:torch_0/brightness",
        "/sys/devices/platform/soc/c440000.qcom,spmi/spmi-0/spmi0-02/c440000.qcom,spmi:qcom,pm8350c@2:qcom,flash_led@ee00/leds/led:torch_1/brightness",
};

static int32_t sTorchStrength = TORCH_DEFAULT_STRENGTH;

/**
 * Write value to path and close file.
 */
template <typename T>
static void set(const char* path, const T& value) {
    std::ofstream file(path);
    file << value;
}

bool supportsTorchStrengthControlExt() {
    return true;
}

int32_t getTorchDefaultStrengthLevelExt() {
    return TORCH_DEFAULT_STRENGTH;
}

int32_t getTorchMaxStrengthLevelExt() {
    // 200 mA per channel (400 mA pre-symmetry, within 500 mA max_brightness)
    return TORCH_MAX_STRENGTH;
}

int32_t getTorchStrengthLevelExt() {
    return sTorchStrength;
}

void setTorchStrengthLevelExt(int32_t torchStrength, bool enabled) {
    if (!enabled || torchStrength <= 0) {
        sTorchStrength = TORCH_DEFAULT_STRENGTH;
        return;
    }

    // pm8350c_switch2 enables symmetry across (torch_0, torch_3) and
    // (torch_1, torch_2), halving the requested current per channel.
    // Write 2x to torch_0 and torch_1 only — matching cam_flash — and never
    // write 0 or touch led:switch_2, since writing 0 to LED sysfs calls
    // led_trigger_remove() and permanently detaches the kernel LED trigger
    // used by cam_flash.
    int32_t current = torchStrength * 2;
    for (const char* path : kTorchLedPaths) {
        set(path, current);
    }
    sTorchStrength = torchStrength;
}
