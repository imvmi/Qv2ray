// Apple headers first, before Qt defines its keyword macros.
#import <ServiceManagement/ServiceManagement.h>

#include "QvAutoLaunch.hpp"

#include "base/Qv2rayBase.hpp"

#define QV_MODULE_NAME "AutoLaunch"

namespace Qv2ray::components::autolaunch
{
    bool GetLaunchAtLoginStatus()
    {
        return SMAppService.mainAppService.status == SMAppServiceStatusEnabled;
    }

    void SetLaunchAtLoginStatus(bool enable)
    {
        // Also covers a registration that the user still has to approve: keep it when the
        // preferences window resets its checkbox, or there would be nothing left to approve.
        if (GetLaunchAtLoginStatus() == enable)
            return;

        SMAppService *service = SMAppService.mainAppService;
        NSError *error = nil;
        const bool succeeded = enable ? [service registerAndReturnError:&error] : [service unregisterAndReturnError:&error];
        if (!succeeded)
        {
            LOG("Failed to change the login item: " + QString::fromNSString(error.localizedDescription));
        }

        // The user has turned Qv2ray off in System Settings before, and only they can turn it on again.
        if (enable && service.status == SMAppServiceStatusRequiresApproval)
        {
            LOG("The login item needs approval in System Settings.");
            [SMAppService openSystemSettingsLoginItems];
        }
    }
} // namespace Qv2ray::components::autolaunch
