#if defined(DM_PLATFORM_ANDROID)

#include <dmsdk/dlib/android.h>
#include "permissions_callback_private.h"
#include "com_defold_permissions_PermissionsJNI.h"

JNIEXPORT void JNICALL Java_com_defold_permissions_PermissionsJNI_permissionsResultReady(JNIEnv* env, jclass cls, jint prompt_id)
{
    // The batch belongs to the Java fragment. Only signal the engine thread.
    const int32_t results_ready = 1;
    dmPermissions::CompletePrompt(prompt_id, results_ready);
}

namespace dmPermissions {

struct Permissions
{
    jobject   m_PermissionsJNI;
    jmethodID m_Check;
    jmethodID m_Request;
    jmethodID m_GetResults;
    jmethodID m_Close;
};

static Permissions g_Permissions;

void Initialize_Ext()
{
    if (g_Permissions.m_PermissionsJNI)
    {
        return;
    }

    dmAndroid::ThreadAttacher threadAttacher;
    JNIEnv* env = threadAttacher.GetEnv();
    jclass cls = dmAndroid::LoadClass(env, "com.defold.permissions.PermissionsJNI");
    g_Permissions.m_Check = env->GetMethodID(cls, "check", "(Ljava/lang/String;)I");
    g_Permissions.m_Request = env->GetMethodID(cls, "request", "([Ljava/lang/String;I)V");
    g_Permissions.m_GetResults = env->GetMethodID(cls, "getResults", "()[I");
    g_Permissions.m_Close = env->GetMethodID(cls, "close", "()V");

    jmethodID constructor = env->GetMethodID(cls, "<init>", "(Landroid/app/Activity;)V");
    jobject instance = env->NewObject(cls, constructor, threadAttacher.GetActivity()->clazz);
    g_Permissions.m_PermissionsJNI = env->NewGlobalRef(instance);
    env->DeleteLocalRef(instance);
    env->DeleteLocalRef(cls);
}

void Finalize_Ext()
{
    if (g_Permissions.m_PermissionsJNI)
    {
        dmAndroid::ThreadAttacher threadAttacher;
        JNIEnv* env = threadAttacher.GetEnv();
        env->CallVoidMethod(g_Permissions.m_PermissionsJNI, g_Permissions.m_Close);
        env->DeleteGlobalRef(g_Permissions.m_PermissionsJNI);
        g_Permissions.m_PermissionsJNI = 0;
    }
}

int Check(const char* permission)
{
    dmAndroid::ThreadAttacher threadAttacher;
    JNIEnv* env = threadAttacher.GetEnv();
    jstring name = env->NewStringUTF(permission);
    jint result = env->CallIntMethod(g_Permissions.m_PermissionsJNI, g_Permissions.m_Check, name);
    env->DeleteLocalRef(name);
    return result;
}

bool ResolvePermissions(PendingRequest& request)
{
    dmAndroid::ThreadAttacher threadAttacher;
    JNIEnv* env = threadAttacher.GetEnv();
    const jsize count = request.m_Permissions.Size();
    jclass string_class = env->FindClass("java/lang/String");
    jobjectArray names = env->NewObjectArray(count, string_class, NULL);
    env->DeleteLocalRef(string_class);
    for (jsize i = 0; i < count; ++i)
    {
        jstring name = env->NewStringUTF(request.m_Permissions[i].m_Name);
        env->SetObjectArrayElement(names, i, name);
        env->DeleteLocalRef(name);
    }
    env->CallVoidMethod(g_Permissions.m_PermissionsJNI, g_Permissions.m_Request, names, BeginPrompt());
    env->DeleteLocalRef(names);
    return false;
}

void ReadPromptResult(PendingRequest& request, int32_t)
{
    dmAndroid::ThreadAttacher threadAttacher;
    JNIEnv* env = threadAttacher.GetEnv();
    const jsize count = request.m_Permissions.Size();
    jintArray results = (jintArray)env->CallObjectMethod(g_Permissions.m_PermissionsJNI, g_Permissions.m_GetResults);
    if (results && env->GetArrayLength(results) == count)
    {
        jint* values = env->GetIntArrayElements(results, NULL);
        for (jsize i = 0; i < count; ++i)
        {
            request.m_Permissions[i].m_Result = values[i];
        }
        env->ReleaseIntArrayElements(results, values, JNI_ABORT);
    }
    env->DeleteLocalRef(results);
    request.m_Next = count;
}

} // namespace dmPermissions

#endif // DM_PLATFORM_ANDROID
