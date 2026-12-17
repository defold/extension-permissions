#if defined(DM_PLATFORM_ANDROID)

#include <jni.h>
/* Header for class com_defold_permissions_PermissionsJNI */

#ifndef COM_DEFOLD_PERMISSIONS_PERMISSIONSJNI_H
#define COM_DEFOLD_PERMISSIONS_PERMISSIONSJNI_H
#ifdef __cplusplus
extern "C" {
#endif
	/*
	* Class:     com_defold_permissions_PermissionsJNI
	* Method:    permissionsResultReady
	* Signature: (I)V
	*/
	JNIEXPORT void JNICALL Java_com_defold_permissions_PermissionsJNI_permissionsResultReady
		(JNIEnv *, jclass, jint);

#ifdef __cplusplus
}
#endif
#endif

#endif
