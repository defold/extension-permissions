#define EXTENSION_NAME PermissionsExt
#define LIB_NAME "Permissions"
#define MODULE_NAME "permissions"

#include "permissions_private.h"

#if defined(DM_PLATFORM_ANDROID) || defined(DM_PERMISSIONS_APPLE)

namespace dmPermissions {

    static int Lua_Check(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 1);
        luaL_checktype(L, 1, LUA_TSTRING);
        lua_pushinteger(L, Check(lua_tostring(L, 1)));
        return 1;
    }

    static int Lua_Request(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 0);
        luaL_checktype(L, 1, LUA_TTABLE);
        luaL_checktype(L, 2, LUA_TFUNCTION);
        int len = lua_objlen(L, 1);
        const char** permissions = (const char**)lua_newuserdata(L, len * sizeof(const char*));
        for (int i = 0; i < len; i++)
        {
            lua_rawgeti(L, 1, i + 1);
            if (lua_type(L, -1) != LUA_TSTRING)
            {
                lua_pop(L, 2);
                return DM_LUA_ERROR("Expected a permission string at index %d.", i + 1);
            }
            permissions[i] = lua_tostring(L, -1);
            lua_pop(L, 1);
        }
        Request(L, 2, permissions, len);
        lua_pop(L, 1);
#if defined(DM_PLATFORM_ANDROID)
        // Preserve the original Android binding's return of the callback argument.
        return 1;
#else
        return 0;
#endif
    }

    static const luaL_reg Module_methods[] =
    {
        {"check", Lua_Check},
        {"request", Lua_Request},
        {0, 0}
    };

    static void LuaInit(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 0);
        luaL_register(L, MODULE_NAME, Module_methods);

        #define SET_PERMISSION(name) \
        lua_pushstring(L, name); \
        lua_setfield(L, -2, #name);

        SET_PERMISSION(CAMERA)
        SET_PERMISSION(MICROPHONE)
        SET_PERMISSION(BLUETOOTH_CONNECT)
        SET_PERMISSION(BLUETOOTH_SCAN)
        SET_PERMISSION(BLUETOOTH_ADVERTISE)
        #undef SET_PERMISSION

        #define SETCONSTANT(name) \
        lua_pushnumber(L, (lua_Number) name); \
        lua_setfield(L, -2, #name);

        SETCONSTANT(PERMISSION_GRANTED)
        SETCONSTANT(PERMISSION_DENIED)
        SETCONSTANT(PERMISSION_SHOW_RATIONALE)
        SETCONSTANT(PERMISSION_NOT_DETERMINED)
        SETCONSTANT(PERMISSION_RESTRICTED)
        #undef SETCONSTANT

        lua_pop(L, 1);
    }

    static dmExtension::Result Initialize(dmExtension::Params* params)
    {
        LuaInit(params->m_L);
        Initialize_Ext();
        return dmExtension::RESULT_OK;
    }

    static dmExtension::Result Update(dmExtension::Params* params)
    {
        UpdateCallback();
        return dmExtension::RESULT_OK;
    }

    static dmExtension::Result Finalize(dmExtension::Params* params)
    {
        FinalizeCallback();
        return dmExtension::RESULT_OK;
    }

} //namespace

DM_DECLARE_EXTENSION(EXTENSION_NAME, LIB_NAME, 0, 0, dmPermissions::Initialize, dmPermissions::Update, 0, dmPermissions::Finalize)

#else

static  dmExtension::Result InitializePermissions(dmExtension::Params* params)
{
    dmLogInfo("Registered extension %s (null)", LIB_NAME);
    return dmExtension::RESULT_OK;
}

static dmExtension::Result FinalizePermissions(dmExtension::Params* params)
{
    return dmExtension::RESULT_OK;
}

DM_DECLARE_EXTENSION(EXTENSION_NAME, LIB_NAME, 0, 0, InitializePermissions, 0, 0, FinalizePermissions)

#endif
