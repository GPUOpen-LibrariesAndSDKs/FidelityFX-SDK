// This file is part of the FidelityFX SDK.
//
// Copyright (C) 2026 Advanced Micro Devices, Inc.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files(the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions :
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#include "../ffx_provider.h"

#include <cstdio>
#include <utility>

#if defined(_GAMING_XBOX) || defined(_WINDOWS) || defined(PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <libloaderapi.h>
#else
#include <dlfcn.h>
#endif

namespace
{
const char* GetProviderBasename(ffxStructType_t descType)
{
    switch (descType & FFX_API_EFFECT_MASK)
    {
    case FFX_API_EFFECT_ID_UPSCALE:
        return "upscaler";
    case FFX_API_EFFECT_ID_FRAMEGENERATION:
    case FFX_API_EFFECT_ID_FRAMEGENERATIONSWAPCHAIN:
    case FFX_API_EFFECT_ID_FRAMEGENERATIONSWAPCHAIN_VK:
        return "framegeneration";
    case FFX_API_EFFECT_ID_DENOISER:
        return "denoiser";
    case FFX_API_EFFECT_ID_RADIANCECACHE:
        return "radiancecache";
    default:
        return nullptr;
    }
}
}

ffxProviderExternal::ffxProviderExternal(void* device, ffxStructType_t descType)
    : ffxProvider(0, descType & FFX_API_EFFECT_MASK, nullptr)
{
    const char* basename = GetProviderBasename(descType);
    if (!basename)
        return;

    char moduleName[64];
#if defined(_GAMING_XBOX) || defined(_WINDOWS) || defined(PLATFORM_WINDOWS)
    snprintf(moduleName, sizeof(moduleName), "amd_fidelityfx_%s_vk.dll", basename);
    module = LoadLibraryA(moduleName);
#else
    snprintf(moduleName, sizeof(moduleName), "libamd_fidelityfx_%s_vk.so", basename);
    module = dlopen(moduleName, RTLD_NOW | RTLD_LOCAL);
#endif
    if (!module)
        return;

    ffxLoadFunctions(&functions, module);
    if (!functions.CreateContext || !functions.DestroyContext || !functions.Configure || !functions.Query || !functions.Dispatch)
        return;

    uint64_t count = 0;
    ffxQueryDescGetVersions query{};
    query.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    query.createDescType = descType;
    query.device = device;
    query.outputCount = &count;
    if (functions.Query(nullptr, &query.header) != FFX_API_RETURN_OK || count == 0)
        return;

    uint64_t versionId = 0;
    const char* name = nullptr;
    count = 1;
    query.versionIds = &versionId;
    query.versionNames = &name;
    if (functions.Query(nullptr, &query.header) != FFX_API_RETURN_OK || count == 0 || !name)
        return;

    Id = versionId;
    versionName = name;
    VersionName = versionName.c_str();
    valid = true;
}

ffxProviderExternal::~ffxProviderExternal()
{
    if (module)
    {
#if defined(_GAMING_XBOX) || defined(_WINDOWS) || defined(PLATFORM_WINDOWS)
        FreeLibrary(static_cast<HMODULE>(module));
#else
        dlclose(module);
#endif
    }
}

ffxProviderExternal::ffxProviderExternal(ffxProviderExternal&& other) noexcept
    : ffxProvider(other.Id, other.EffectId, nullptr)
    , module(std::exchange(other.module, nullptr))
    , functions(std::exchange(other.functions, ffxFunctions{}))
    , versionName(std::move(other.versionName))
    , valid(std::exchange(other.valid, false))
{
    RefCount = std::exchange(other.RefCount, 0);
    VersionName = valid ? versionName.c_str() : nullptr;
    other.VersionName = nullptr;
}

bool ffxProviderExternal::Valid() const
{
    return valid;
}

ffxReturnCode_t ffxProviderExternal::CreateContext(ffxContext* context, ffxCreateContextDescHeader* desc, Allocator& alloc)
{
    if (!valid)
        return FFX_API_RETURN_NO_PROVIDER;
    if (!context || !desc)
        return FFX_API_RETURN_ERROR_PARAMETER;

    const ffxReturnCode_t result = functions.CreateContext(context, desc, alloc.cb);
    if (result != FFX_API_RETURN_OK)
    {
        RefCount = 0;
        return result;
    }
    if (!*context)
    {
        RefCount = 0;
        return FFX_API_RETURN_ERROR_RUNTIME_ERROR;
    }

    reinterpret_cast<InternalContextHeader*>(*context)->provider = this;
    return FFX_API_RETURN_OK;
}

ffxReturnCode_t ffxProviderExternal::DestroyContext(ffxContext* context, Allocator& alloc)
{
    if (!valid)
        return FFX_API_RETURN_NO_PROVIDER;

    const ffxReturnCode_t result = functions.DestroyContext(context, alloc.cb);
    if (RefCount > 0)
        --RefCount;
    return result;
}

ffxReturnCode_t ffxProviderExternal::Configure(ffxContext* context, const ffxConfigureDescHeader* desc) const
{
    return valid ? functions.Configure(context, desc) : FFX_API_RETURN_NO_PROVIDER;
}

ffxReturnCode_t ffxProviderExternal::Query(ffxContext* context, ffxQueryDescHeader* desc) const
{
    return valid ? functions.Query(context, desc) : FFX_API_RETURN_NO_PROVIDER;
}

ffxReturnCode_t ffxProviderExternal::Dispatch(ffxContext* context, const ffxDispatchDescHeader* desc) const
{
    return valid ? functions.Dispatch(context, desc) : FFX_API_RETURN_NO_PROVIDER;
}
