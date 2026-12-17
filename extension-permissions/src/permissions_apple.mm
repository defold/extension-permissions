#include "permissions_private.h"

#if defined(DM_PERMISSIONS_APPLE)

#include "permissions_callback_private.h"
#import <AVFoundation/AVFoundation.h>
#import <CoreBluetooth/CoreBluetooth.h>
#include <string.h>

static int BluetoothStatus() API_AVAILABLE(macos(10.15), ios(13.1))
{
    switch ([CBManager authorization])
    {
        case CBManagerAuthorizationAllowedAlways: return dmPermissions::PERMISSION_GRANTED;
        case CBManagerAuthorizationDenied:        return dmPermissions::PERMISSION_DENIED;
        case CBManagerAuthorizationRestricted:    return dmPermissions::PERMISSION_RESTRICTED;
        case CBManagerAuthorizationNotDetermined: return dmPermissions::PERMISSION_NOT_DETERMINED;
    }
    return dmPermissions::PERMISSION_DENIED;
}

@interface DMPermissionsBluetoothDelegate : NSObject<CBCentralManagerDelegate>
@property(nonatomic, assign) int32_t promptId;
@end

@implementation DMPermissionsBluetoothDelegate
- (void)centralManagerDidUpdateState:(CBCentralManager*)manager
{
    if (@available(macOS 10.15, iOS 13.1, *))
    {
        int result = BluetoothStatus();
        if (result == dmPermissions::PERMISSION_NOT_DETERMINED)
        {
            if (manager.state != CBManagerStateUnsupported && manager.state != CBManagerStateUnauthorized)
            {
                return;
            }
            result = dmPermissions::PERMISSION_DENIED;
        }
        dmPermissions::CompletePrompt(self.promptId, result);
    }
}
@end

namespace dmPermissions {

static DMPermissionsBluetoothDelegate* g_BluetoothDelegate;
static CBCentralManager* g_BluetoothManager;

void Initialize_Ext()
{
}

static void ReleaseBluetoothManager()
{
    g_BluetoothManager.delegate = nil;
#if !__has_feature(objc_arc)
    [g_BluetoothManager release];
    [g_BluetoothDelegate release];
#endif
    g_BluetoothManager = nil;
    g_BluetoothDelegate = nil;
}

void Finalize_Ext()
{
    ReleaseBluetoothManager();
}

static bool HasUsageDescription(NSString* key)
{
    // Requesting access without a usage description can terminate the app.
    id description = [[NSBundle mainBundle] objectForInfoDictionaryKey:key];
    if (![description isKindOfClass:[NSString class]] ||
        ![description stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]].length)
    {
        dmLogError("Missing or empty %s in Info.plist.", [key UTF8String]);
        return false;
    }
    return true;
}

static int MediaStatus(AVMediaType type, NSString* key)
{
    if (!HasUsageDescription(key))
    {
        return PERMISSION_DENIED;
    }
    if (@available(macOS 10.14, iOS 7.0, *))
    {
        switch ([AVCaptureDevice authorizationStatusForMediaType:type])
        {
            case AVAuthorizationStatusAuthorized:    return PERMISSION_GRANTED;
            case AVAuthorizationStatusDenied:        return PERMISSION_DENIED;
            case AVAuthorizationStatusRestricted:    return PERMISSION_RESTRICTED;
            case AVAuthorizationStatusNotDetermined: return PERMISSION_NOT_DETERMINED;
        }
    }
    return PERMISSION_DENIED;
}

static bool IsBluetoothPermission(const char* permission)
{
    return strcmp(permission, BLUETOOTH_CONNECT) == 0 ||
           strcmp(permission, BLUETOOTH_SCAN) == 0 ||
           strcmp(permission, BLUETOOTH_ADVERTISE) == 0;
}

int Check(const char* permission)
{
    if (strcmp(permission, CAMERA) == 0)
    {
        return MediaStatus(AVMediaTypeVideo, @"NSCameraUsageDescription");
    }
    if (strcmp(permission, MICROPHONE) == 0)
    {
        return MediaStatus(AVMediaTypeAudio, @"NSMicrophoneUsageDescription");
    }
    if (IsBluetoothPermission(permission))
    {
        if (@available(macOS 10.15, iOS 13.1, *))
        {
            if (HasUsageDescription(@"NSBluetoothAlwaysUsageDescription"))
            {
                return BluetoothStatus();
            }
        }
        return PERMISSION_DENIED;
    }
    dmLogWarning("Unsupported Apple permission '%s'.", permission);
    return PERMISSION_DENIED;
}

static void RequestAccess(const char* permission) API_AVAILABLE(macos(10.14), ios(7.0))
{
    const int32_t prompt_id = BeginPrompt();
    if (IsBluetoothPermission(permission))
    {
        // Creating a manager requests authorization without starting a scan.
        g_BluetoothDelegate = [[DMPermissionsBluetoothDelegate alloc] init];
        g_BluetoothDelegate.promptId = prompt_id;
        g_BluetoothManager = [[CBCentralManager alloc] initWithDelegate:g_BluetoothDelegate
                                                                 queue:nil
                                                               options:@{CBCentralManagerOptionShowPowerAlertKey: @NO}];
        if (!g_BluetoothManager)
        {
            CompletePrompt(prompt_id, PERMISSION_DENIED);
        }
        return;
    }

    AVMediaType type = strcmp(permission, CAMERA) == 0 ? AVMediaTypeVideo : AVMediaTypeAudio;
    [AVCaptureDevice requestAccessForMediaType:type completionHandler:^(BOOL granted) {
        CompletePrompt(prompt_id, granted ? PERMISSION_GRANTED : PERMISSION_DENIED);
    }];
}

void ReadPromptResult(PendingRequest& request, int32_t result)
{
    request.m_Permissions[request.m_Next++].m_Result = result;
    if (g_BluetoothDelegate)
    {
        ReleaseBluetoothManager();
    }
}

static int CheckRequestPermission(const PendingRequest& request)
{
    const char* name = request.m_Permissions[request.m_Next].m_Name;
    if (IsBluetoothPermission(name))
    {
        // All three operations share one Core Bluetooth authorization per batch.
        for (uint32_t i = 0; i < request.m_Next; ++i)
        {
            const Permission& previous = request.m_Permissions[i];
            if (IsBluetoothPermission(previous.m_Name))
            {
                return previous.m_Result;
            }
        }
    }
    return Check(name);
}

bool ResolvePermissions(PendingRequest& request)
{
    while (request.m_Next < request.m_Permissions.Size())
    {
        Permission& permission = request.m_Permissions[request.m_Next];
        permission.m_Result = CheckRequestPermission(request);
        if (permission.m_Result == PERMISSION_NOT_DETERMINED)
        {
            if (@available(macOS 10.14, iOS 7.0, *))
            {
                RequestAccess(permission.m_Name);
                return false;
            }
        }
        ++request.m_Next;
    }
    return true;
}

} // namespace dmPermissions

#endif
