#pragma once

#include <dmsdk/sdk.h>

#if defined(DM_PLATFORM_IOS) || defined(DM_PLATFORM_OSX) || defined(DM_PLATFORM_MACOS)
#define DM_PERMISSIONS_APPLE
#endif

namespace dmPermissions {

    // Keep these names in sync with androidPermission() in PermissionsJNI.java.
    static const char CAMERA[] = "camera";
    static const char MICROPHONE[] = "microphone";
    static const char BLUETOOTH_CONNECT[] = "bluetooth_connect";
    static const char BLUETOOTH_SCAN[] = "bluetooth_scan";
    static const char BLUETOOTH_ADVERTISE[] = "bluetooth_advertise";

    // The Android results must match PermissionsJNI.java.
    enum PermissionsResults
    {
        PERMISSION_GRANTED = 1,
        PERMISSION_DENIED = 2,
        PERMISSION_SHOW_RATIONALE = 3,
        PERMISSION_NOT_DETERMINED = 4,
        PERMISSION_RESTRICTED = 5
    };

    void Initialize_Ext();
    void Finalize_Ext();
    void UpdateCallback();
    void FinalizeCallback();

    int Check(const char *permission);
    void Request(lua_State* L, int callbackIndex, const char **permissions, int len);

} //namespace dmPermissions
