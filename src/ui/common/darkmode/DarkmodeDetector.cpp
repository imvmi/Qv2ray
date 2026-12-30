#include "DarkmodeDetector.hpp"

#include "base/Qv2rayBase.hpp"

#include <CoreFoundation/CoreFoundation.h>
#include <CoreServices/CoreServices.h>

namespace Qv2ray::components::darkmode
{
    // Referenced from github.com/keepassxreboot/keepassxc. Licensed under GPL2/3.
    // Copyright (C) 2020 KeePassXC Team <team@keepassxc.org>
    bool isDarkMode()
    {
        bool isDark = false;

        CFStringRef uiStyleKey = CFSTR("AppleInterfaceStyle");
        CFStringRef uiStyle = nullptr;
        CFStringRef darkUiStyle = CFSTR("Dark");

        if (uiStyle = (CFStringRef) CFPreferencesCopyAppValue(uiStyleKey, kCFPreferencesCurrentApplication); uiStyle)
        {
            isDark = (kCFCompareEqualTo == CFStringCompare(uiStyle, darkUiStyle, 0));
            CFRelease(uiStyle);
        }

        return isDark;
    }

} // namespace Qv2ray::components::darkmode
