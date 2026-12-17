#pragma once

#include "permissions_private.h"

namespace dmPermissions {

struct Permission
{
    char* m_Name;
    int m_Result;
};

struct PendingRequest
{
    dmScript::LuaCallbackInfo* m_Callback;
    dmArray<Permission> m_Permissions;
    uint32_t m_Next;
};

int32_t BeginPrompt();
void CompletePrompt(int32_t prompt_id, int32_t result);
void ReadPromptResult(PendingRequest& request, int32_t result);
bool ResolvePermissions(PendingRequest& request);

} // namespace dmPermissions
