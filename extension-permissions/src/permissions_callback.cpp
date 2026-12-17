#include "permissions_callback_private.h"

#if defined(DM_PLATFORM_ANDROID) || defined(DM_PERMISSIONS_APPLE)

#include "utils/LuaUtils.h"
#include <dmsdk/dlib/atomic.h>
#include <stdlib.h>
#include <string.h>

namespace dmPermissions {

// Only the engine thread touches the queue and Lua. A callback can enqueue
// more requests, so keep each request stable when the array grows.
static dmArray<PendingRequest*> g_Requests;

// Zero is idle, negative values identify pending prompts, positive values
// signal a result. Only the prompt ID crosses over to the platform callback.
static int32_atomic_t g_PromptState;

int32_t BeginPrompt()
{
    // Keep the sequence across game restarts to reject late responses.
    static int32_t next_prompt_id = INT32_MIN;
    if (next_prompt_id == 0)
    {
        next_prompt_id = INT32_MIN;
    }
    const int32_t prompt_id = next_prompt_id++;
    dmAtomicStore32(&g_PromptState, prompt_id);
    return prompt_id;
}

void CompletePrompt(int32_t prompt_id, int32_t result)
{
    dmAtomicCompareStore32(&g_PromptState, result, prompt_id);
}

void Request(lua_State* L, int callbackIndex, const char** permissions, int len)
{
    dmScript::LuaCallbackInfo* callback = dmScript::CreateCallback(L, callbackIndex);
    if (!callback)
    {
        return;
    }

    PendingRequest* request = new PendingRequest;
    request->m_Callback = callback;
    request->m_Next = 0;
    request->m_Permissions.SetCapacity(len);
    for (int i = 0; i < len; ++i)
    {
        Permission permission = {strdup(permissions[i]), PERMISSION_DENIED};
        request->m_Permissions.Push(permission);
    }

    if (g_Requests.Full())
    {
        g_Requests.OffsetCapacity(4);
    }
    g_Requests.Push(request);
}

static void DestroyRequest(PendingRequest* request)
{
    dmScript::DestroyCallback(request->m_Callback);
    for (uint32_t i = 0; i < request->m_Permissions.Size(); ++i)
    {
        free(request->m_Permissions[i].m_Name);
    }
    delete request;
}

void UpdateCallback()
{
    if (g_Requests.Empty())
    {
        return;
    }

    const int32_t state = dmAtomicGet32(&g_PromptState);
    if (state < 0)
    {
        return;
    }
    PendingRequest& request = *g_Requests.Front();
    if (state > 0)
    {
        dmAtomicStore32(&g_PromptState, 0);
        // Release platform resources even if the script was deleted while waiting.
        ReadPromptResult(request, state);
    }

    dmScript::LuaCallbackInfo* callback = request.m_Callback;
    if (dmScript::IsCallbackValid(callback))
    {
        if (request.m_Next < request.m_Permissions.Size() && !ResolvePermissions(request))
        {
            return;
        }

        if (dmScript::SetupCallback(callback))
        {
            lua_State* L = dmScript::GetCallbackLuaContext(callback);
            lua_newtable(L);
            for (uint32_t i = 0; i < request.m_Permissions.Size(); ++i)
            {
                const Permission& permission = request.m_Permissions[i];
                luaL_push_pair_str_num(L, permission.m_Name, permission.m_Result);
            }
            dmScript::PCall(L, 2, 0);
            dmScript::TeardownCallback(callback);
        }
    }

    DestroyRequest(g_Requests.Front());
    for (uint32_t i = 1; i < g_Requests.Size(); ++i)
    {
        g_Requests[i - 1] = g_Requests[i];
    }
    g_Requests.Pop();
}

void FinalizeCallback()
{
    dmAtomicStore32(&g_PromptState, 0);
    Finalize_Ext();
    for (uint32_t i = 0; i < g_Requests.Size(); ++i)
    {
        DestroyRequest(g_Requests[i]);
    }
    g_Requests.SetCapacity(0);
}

} // namespace dmPermissions

#endif
