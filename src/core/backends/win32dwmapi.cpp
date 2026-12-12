/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * Copyright (C) 2021-2023 wangwenx190 (Yuhang Zhao)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "win32dwmapi_p.h"
#include "qwkwindowsextra_p.h"
namespace QWK {
    Win32DwmApi::~Win32DwmApi() = default;
    bool Win32DwmApi::supportsFrameAttributes() {
        return DynamicApis::instance().pDwmSetWindowAttribute &&
               isWindowsBuildOrGreater(WindowsBuild::Win11);
    }

    bool Win32DwmApi::supportsBorderColor() const {
        return supportsFrameAttributes();
    }

    bool Win32DwmApi::supportsWindowCornerPreference() const {
        return supportsFrameAttributes();
    }

    bool Win32DwmApi::extendFrameMargins(const QMargins &margins) {
        const auto nativeMargins = qmargins2margins(margins);
        const auto extend = DynamicApis::instance().pDwmExtendFrameIntoClientArea;
        return extend && SUCCEEDED(extend(reinterpret_cast<HWND>(m_window), &nativeMargins));
    }

    Win32EffectCapabilities Win32DwmApi::effectCapabilities() const {
        return Win32EffectCapabilities::system();
    }

    HRESULT Win32DwmApi::setSystemBackdrop(int type) {
        return setWindowDwmAttribute(kDwmSystemBackdropType, &type, sizeof(type));
    }

    HRESULT Win32DwmApi::setWindowDwmAttribute(DWORD attribute, const void *value, DWORD size) {
        const auto set = DynamicApis::instance().pDwmSetWindowAttribute;
        if (!set) [[unlikely]]
            return E_NOTIMPL;
        return set(reinterpret_cast<HWND>(m_window), attribute, value, size);
    }

    bool Win32DwmApi::setBlurBehind(bool enable) {
        if (!DynamicApis::instance().pSetWindowCompositionAttribute)
            return false;
        ACCENT_POLICY policy = {};
        policy.dwAccentState = enable ? kAccentBlurBehind : kAccentDisabled;
        return setAccentPolicy(policy);
    }

    bool Win32DwmApi::setAccentPolicy(const ACCENT_POLICY &policy) {
        auto value = policy;
        WINDOWCOMPOSITIONATTRIBDATA data = {WindowCompositionAttribute::AccentPolicy, &value,
                                            sizeof(value)};
        const auto set = DynamicApis::instance().pSetWindowCompositionAttribute;
        return set && set(reinterpret_cast<HWND>(m_window), &data);
    }

}
