---
title: Defold Permissions documentation
brief: Extension to query for and request application permissions from the user or operating system.
---

# Defold Permissions documentation

Use `permissions.check()` to read the current permission status and `permissions.request()` to ask for access on Android, macOS and iOS.

## Installation

To use this library in your Defold project, add the needed version URL to your `game.project` dependencies from [Releases](https://github.com/defold/extension-permissions/releases)

<img width="401" alt="image" src="https://user-images.githubusercontent.com/2209596/202223571-c77f0304-5202-4314-869d-7a90bbeec5ec.png">


## Permission names

Use the same string constants on all three platforms. The extension translates each name for both `check()` and `request()`.

| Lua constant | String value | Android permission (API 31+) | macOS and iOS |
| --- | --- | --- | --- |
| `permissions.CAMERA` | `"camera"` | `android.permission.CAMERA` | Video capture |
| `permissions.MICROPHONE` | `"microphone"` | `android.permission.RECORD_AUDIO` | Audio capture |
| `permissions.BLUETOOTH_CONNECT` | `"bluetooth_connect"` | `android.permission.BLUETOOTH_CONNECT` | Core Bluetooth |
| `permissions.BLUETOOTH_SCAN` | `"bluetooth_scan"` | `android.permission.BLUETOOTH_SCAN` | Core Bluetooth |
| `permissions.BLUETOOTH_ADVERTISE` | `"bluetooth_advertise"` | `android.permission.BLUETOOTH_ADVERTISE` | Core Bluetooth |

For example, ask for camera and microphone access when the player starts a video call.

```lua
local camera = permissions.CAMERA
local microphone = permissions.MICROPHONE
permissions.request({camera, microphone}, function(self, result)
    self.can_send_video = result[camera] == permissions.PERMISSION_GRANTED
    self.can_send_audio = result[microphone] == permissions.PERMISSION_GRANTED
end)
```

The callback runs once per request, including when no prompt was necessary. Results use the names you passed in. The [example project](https://github.com/defold/extension-permissions/blob/master/example/gui.gui_script) checks camera and microphone access on startup and requests both when you tap or click.

## Permission results

All five result constants are defined on Android, macOS and iOS. You can compare a result with any of them in shared Lua code.

| Result | Android | macOS and iOS |
| --- | --- | --- |
| `PERMISSION_GRANTED` | Access granted | Access granted |
| `PERMISSION_DENIED` | Access unavailable, including before the first request | The user denied access and can change it in Settings. Also returned for unsupported names or missing usage descriptions. |
| `PERMISSION_SHOW_RATIONALE` | Explain why access is needed before requesting it | Never returned |
| `PERMISSION_NOT_DETERMINED` | Never returned | The user hasn't decided yet. A request can show a prompt. |
| `PERMISSION_RESTRICTED` | Never returned | A system restriction such as parental controls prevents the user from granting access. |

## Android setup

Android requires API level 23 or newer. Declare each permission your app uses in `AndroidManifest.xml`. For the video call example, add these declarations inside `<manifest>`.

```xml
<uses-permission android:name="android.permission.CAMERA" />
<uses-permission android:name="android.permission.RECORD_AUDIO" />
```

Android also accepts full permission names in `check()` and `request()`. You can mix them with the shared constants. For example, an app that attaches a photo to a contact could use the following code after also declaring `android.permission.READ_CONTACTS`.

```lua
local contacts = "android.permission.READ_CONTACTS"
local status = permissions.check(contacts)
if status == permissions.PERMISSION_SHOW_RATIONALE then
    -- Explain the need for contact access before asking again.
    return
end
permissions.request({permissions.CAMERA, contacts}, function(self, result)
    self.can_take_photos = result[permissions.CAMERA] == permissions.PERMISSION_GRANTED
    self.can_read_contacts = result[contacts] == permissions.PERMISSION_GRANTED
end)
```

If you request both `permissions.CAMERA` and `"android.permission.CAMERA"`, Android receives one camera request and the callback includes both keys. Some permissions must be requested separately. See [Request runtime permissions](https://developer.android.com/training/permissions/requesting).

### Bluetooth on Android

On Android 12 and later, apps targeting API 31 or newer use the three permissions in the table above. Request only the operations your app needs. For example, to find nearby devices and connect to one of them, request scanning and connecting together.

```lua
local scan = permissions.BLUETOOTH_SCAN
local connect = permissions.BLUETOOTH_CONNECT
permissions.request({scan, connect}, function(self, result)
    self.can_scan = result[scan] == permissions.PERMISSION_GRANTED
    self.can_connect = result[connect] == permissions.PERMISSION_GRANTED
end)
```

On earlier Android versions or when targeting API 30 or lower, `BLUETOOTH_CONNECT` maps to `android.permission.BLUETOOTH` and `BLUETOOTH_ADVERTISE` maps to `android.permission.BLUETOOTH_ADMIN`. **Scanning can show a location prompt** because `BLUETOOTH_SCAN` maps to `android.permission.ACCESS_FINE_LOCATION`. Legacy discovery also requires `BLUETOOTH_ADMIN` in the manifest.

The following manifest entries cover all three operations for an app targeting API 31 or newer that never derives physical location from scans. Omit permissions for operations you don't use.

```xml
<uses-permission android:name="android.permission.BLUETOOTH" android:maxSdkVersion="30" />
<uses-permission android:name="android.permission.BLUETOOTH_ADMIN" android:maxSdkVersion="30" />
<uses-permission android:name="android.permission.ACCESS_FINE_LOCATION" android:maxSdkVersion="30" />
<uses-permission android:name="android.permission.BLUETOOTH_CONNECT" />
<uses-permission android:name="android.permission.BLUETOOTH_SCAN" android:usesPermissionFlags="neverForLocation" />
<uses-permission android:name="android.permission.BLUETOOTH_ADVERTISE" />
```

The `neverForLocation` flag can filter out some Bluetooth beacons. See [Android Bluetooth permissions](https://developer.android.com/develop/connectivity/bluetooth/bt-permissions) for location and background scanning requirements.

## macOS and iOS setup

In the **Permissions** section of `game.project`, explain why your app needs each resource it uses. Apple shows this text in the permission prompt. Omit settings for resources you don't use.

```ini
[permissions]
camera_usage_description = Take a photo for your player profile.
microphone_usage_description = Talk to teammates during a match.
bluetooth_usage_description = Connect to your heart rate monitor.
```

Defold [merges these descriptions](https://defold.com/manuals/extensions-manifest-merge-tool/) into the app's `Info.plist`. You can also supply the keys in your own manifest. Test with a bundled app so it has the correct `Info.plist`.

| Lua permission | Info.plist key | macOS Hardened Runtime | macOS App Sandbox |
| --- | --- | --- | --- |
| `permissions.CAMERA` | `NSCameraUsageDescription` | [`com.apple.security.device.camera`](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.device.camera) | `com.apple.security.device.camera` |
| `permissions.MICROPHONE` | `NSMicrophoneUsageDescription` | [`com.apple.security.device.audio-input`](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.device.audio-input) | [`com.apple.security.device.microphone`](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.device.microphone) |
| All three Bluetooth constants | [`NSBluetoothAlwaysUsageDescription`](https://developer.apple.com/documentation/bundleresources/information-property-list/nsbluetoothalwaysusagedescription) | — | [`com.apple.security.device.bluetooth`](https://developer.apple.com/documentation/bundleresources/entitlements/com.apple.security.device.bluetooth) |

When [signing a macOS app](https://defold.com/manuals/macos/), enable the entitlements for the capabilities and resources you use. The extension asks for the user's permission at runtime. It cannot change the app's signing entitlements. On iOS, supply the usage descriptions and use the same Lua permission names.

If a usage description is missing or empty, the extension logs an error and reports `PERMISSION_DENIED` for that resource. This avoids [requesting access without a usage description](https://developer.apple.com/documentation/avfoundation/requesting-authorization-to-capture-and-save-media), which can terminate the app. An unsupported permission name also reports `PERMISSION_DENIED` and logs a warning.

On macOS and iOS the extension presents prompts one at a time in the order you supply. Only a permission with status `PERMISSION_NOT_DETERMINED` can show a prompt. After denial or restriction, a request returns the current status without another prompt.

Connecting, scanning and advertising share one [Core Bluetooth authorization](https://developer.apple.com/documentation/corebluetooth/cbmanager/authorization-swift.type.property) on macOS 10.15 and iOS 13.1 or later. Requesting multiple Bluetooth operations shows at most one Bluetooth prompt. The callback returns the same status under each requested Bluetooth key. A grant tells you the app may use Bluetooth. It does not indicate whether the radio is on or a device is connected.

## Source code

The source code is available on [GitHub](https://github.com/defold/extension-permissions)


## API reference
