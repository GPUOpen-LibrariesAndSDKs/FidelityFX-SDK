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

#include "../../denoisers/include/ffx_denoiser.h"
#include "../include/ffx_api_loader.h"
#include "../include/vk/ffx_api_vk.h"

#include <dlfcn.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string_view>

namespace
{
bool Check(bool condition, std::string_view message)
{
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

PFN_vkGetDeviceProcAddr TestDeviceProcAddr()
{
    return reinterpret_cast<PFN_vkGetDeviceProcAddr>(static_cast<uintptr_t>(0x1));
}
}

int main(int argc, char** argv)
{
    if (!Check(argc == 3, "usage: no_provider_smoke <no_provider|external_provider> <loader path>"))
        return 2;

    const bool expectProvider = std::string_view(argv[1]) == "external_provider";
    if (!Check(expectProvider || std::string_view(argv[1]) == "no_provider", "unknown test mode"))
        return 2;

    void* loader = dlopen(argv[2], RTLD_NOW | RTLD_LOCAL);
    if (!loader)
    {
        const char* error = dlerror();
        std::cerr << (error ? error : "dlopen failed") << '\n';
        return 1;
    }

    ffxFunctions functions{};
    ffxLoadFunctions(&functions, loader);
    bool ok = Check(functions.CreateContext && functions.DestroyContext && functions.Configure && functions.Query && functions.Dispatch,
                    "ffxLoadFunctions did not resolve all five API functions");

    VkDeviceContext deviceContext{
        reinterpret_cast<VkDevice>(static_cast<uintptr_t>(0x1234)),
        reinterpret_cast<VkPhysicalDevice>(static_cast<uintptr_t>(0x5678)),
        TestDeviceProcAddr(),
    };

    uint64_t count = 0;
    ffxQueryDescGetVersions countQuery{};
    countQuery.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    countQuery.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_DENOISER;
    countQuery.device = &deviceContext;
    countQuery.outputCount = &count;
    ok = Check(functions.Query(nullptr, &countQuery.header) == FFX_API_RETURN_OK, "version-count query failed") && ok;
    ok = Check(count == (expectProvider ? 1u : 0u), "unexpected provider count") && ok;

    uint64_t versionId = 0;
    const char* versionName = nullptr;
    count = 1;
    ffxQueryDescGetVersions versionQuery = countQuery;
    versionQuery.versionIds = &versionId;
    versionQuery.versionNames = &versionName;
    ok = Check(functions.Query(nullptr, &versionQuery.header) == FFX_API_RETURN_OK, "version query failed") && ok;
    ok = Check(count == (expectProvider ? 1u : 0u), "unexpected version query count") && ok;

    FfxApiEffectMemoryUsage memoryUsage{};
    ffxQueryDescDenoiserGetGPUMemoryUsage memoryQuery{};
    memoryQuery.header.type = FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE;
    memoryQuery.device = &deviceContext;
    memoryQuery.gpuMemoryUsage = &memoryUsage;
    const ffxReturnCode_t memoryResult = functions.Query(nullptr, &memoryQuery.header);
    ok = Check(memoryResult == (expectProvider ? FFX_API_RETURN_OK : FFX_API_RETURN_NO_PROVIDER),
               "unexpected denoiser memory query result") && ok;

    if (expectProvider)
    {
        ok = Check(versionId == 0x80000001, "unexpected external provider version ID") && ok;
        ok = Check(versionName && std::strcmp(versionName, "Vulkan test provider") == 0,
                   "unexpected external provider version name") && ok;
        ok = Check(memoryUsage.totalUsageInBytes == 4096, "unexpected external provider memory usage") && ok;
    }
    else
    {
        ffxCreateContextDescDenoiser createDesc{};
        createDesc.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_DENOISER;
        createDesc.version = FFX_DENOISER_VERSION;
        ffxContext context = reinterpret_cast<ffxContext>(static_cast<uintptr_t>(0x1));
        ok = Check(functions.CreateContext(&context, &createDesc.header, nullptr) == FFX_API_RETURN_NO_PROVIDER,
                   "missing provider did not return FFX_API_RETURN_NO_PROVIDER") && ok;
        ok = Check(context == nullptr, "missing provider created a context") && ok;
    }

    dlclose(loader);
    return ok ? 0 : 1;
}
