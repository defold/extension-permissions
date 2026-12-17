package com.defold.permissions;

import android.Manifest;
import android.app.Activity;
import android.app.Fragment;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;

import java.util.HashSet;
import java.util.LinkedHashSet;

public class PermissionsJNI {
    private static native void permissionsResultReady(int promptId);

    // Keep in sync with PermissionsResults in permissions_private.h.
    private static final int PERMISSION_GRANTED = 1;
    private static final int PERMISSION_DENIED = 2;
    private static final int PERMISSION_SHOW_RATIONALE = 3;

    private final Activity activity;
    private final PermissionsFragment permissionsFragment;
    private final boolean useNearbyDevicesPermissions;

    public PermissionsJNI(Activity activity) {
        this.activity = activity;
        useNearbyDevicesPermissions = Build.VERSION.SDK_INT >= Build.VERSION_CODES.S
                && activity.getApplicationInfo().targetSdkVersion >= Build.VERSION_CODES.S;
        permissionsFragment = new PermissionsFragment();
        activity.getFragmentManager().beginTransaction().add(permissionsFragment, PermissionsFragment.TAG).commit();
    }

    public void close() {
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (!activity.isDestroyed()) {
                    activity.getFragmentManager().beginTransaction().remove(permissionsFragment).commitAllowingStateLoss();
                }
            }
        });
    }

    private String androidPermission(String permission) {
        switch (permission) {
            case "camera":
                return Manifest.permission.CAMERA;
            case "microphone":
                return Manifest.permission.RECORD_AUDIO;
            case "bluetooth_connect":
                return useNearbyDevicesPermissions ? Manifest.permission.BLUETOOTH_CONNECT : Manifest.permission.BLUETOOTH;
            case "bluetooth_scan":
                // Legacy discovery also requires BLUETOOTH_ADMIN in the manifest.
                return useNearbyDevicesPermissions ? Manifest.permission.BLUETOOTH_SCAN : Manifest.permission.ACCESS_FINE_LOCATION;
            case "bluetooth_advertise":
                return useNearbyDevicesPermissions ? Manifest.permission.BLUETOOTH_ADVERTISE : Manifest.permission.BLUETOOTH_ADMIN;
            default:
                return permission;
        }
    }

    public int check(String name) {
        String permission = androidPermission(name);
        if (ContextCompat.checkSelfPermission(activity.getApplicationContext(), permission) == PackageManager.PERMISSION_GRANTED) {
            return PERMISSION_GRANTED;
        }
        if (ActivityCompat.shouldShowRequestPermissionRationale(activity, permission)) {
            return PERMISSION_SHOW_RATIONALE;
        }
        return PERMISSION_DENIED;
    }

    public void request(final String[] names, final int promptId) {
        if (Build.VERSION.SDK_INT < 23) {
            int[] results = new int[names.length];
            for (int i = 0; i < names.length; ++i) {
                results[i] = check(names[i]);
            }
            permissionsFragment.results = results;
            permissionsResultReady(promptId);
            return;
        }

        final String[] permissions = new String[names.length];
        for (int i = 0; i < names.length; ++i) {
            permissions[i] = androidPermission(names[i]);
        }
        activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                permissionsFragment.request(permissions, promptId);
            }
        });
    }

    public int[] getResults() {
        int[] results = permissionsFragment.results;
        permissionsFragment.results = null;
        return results;
    }

    public static class PermissionsFragment extends Fragment {
        private static final String TAG = "PermissionsFragment";
        private int promptId;
        private String[] requested;
        // The engine starts the next request only after reading this batch.
        private volatile int[] results;

        @Override
        public void onCreate(Bundle savedInstanceState) {
            super.onCreate(savedInstanceState);
            setRetainInstance(true);
        }

        private void request(String[] permissions, int promptId) {
            this.promptId = promptId;
            requested = permissions;
            // A shared name and its Android string may refer to the same permission.
            LinkedHashSet<String> unique = new LinkedHashSet<>();
            for (String permission : permissions) {
                unique.add(permission);
            }
            requestPermissions(unique.toArray(new String[unique.size()]), getRequestCode());
        }

        private int getRequestCode() {
            // Android reserves the upper 16 bits. Ignore replies to older requests.
            return promptId & 0xffff;
        }

        @Override
        public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
            if (requestCode != getRequestCode() || requested == null) {
                return;
            }

            HashSet<String> granted = new HashSet<>();
            for (int i = 0; i < permissions.length && i < grantResults.length; ++i) {
                if (grantResults[i] == PackageManager.PERMISSION_GRANTED) {
                    granted.add(permissions[i]);
                }
            }

            int[] batch = new int[requested.length];
            for (int i = 0; i < requested.length; ++i) {
                batch[i] = granted.contains(requested[i]) ? PERMISSION_GRANTED : PERMISSION_DENIED;
            }
            requested = null;
            results = batch;
            permissionsResultReady(promptId);
        }
    }
}
