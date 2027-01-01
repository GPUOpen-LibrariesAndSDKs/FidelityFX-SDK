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
#include "../include/vk/ffx_api_vk.h"

#include <cstdint>

extern "C"
{
FFX_API_ENTRY ffxReturnCode_t ffxCreateContext(ffxContext* context, ffxCreateContextDescHeader*, const ffxAllocationCallbacks*)
{
    if (context)
        *context = nullptr;
    return FFX_API_RETURN_OK;
}

FFX_API_ENTRY ffxReturnCode_t ffxDestroyContext(ffxContext*, const ffxAllocationCallbacks*)
{
    return FFX_API_RETURN_OK;
}

FFX_API_ENTRY ffxReturnCode_t ffxConfigure(ffxContext*, const ffxConfigureDescHeader*)
{
    return FFX_API_RETURN_OK;
}

FFX_API_ENTRY ffxReturnCode_t ffxQuery(ffxContext*, ffxQueryDescHeader* header)
{
    if (!header)
        return FFX_API_RETURN_ERROR_UNKNOWN_DESCTYPE;

    if (header->type == FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE)
    {
        auto* desc = reinterpret_cast<ffxQueryDescDenoiserGetGPUMemoryUsage*>(header);
        if (!desc->device || !desc->gpuMemoryUsage)
            return FFX_API_RETURN_ERROR_PARAMETER;

        const auto* device = static_cast<const VkDeviceContext*>(desc->device);
        if (device->vkDevice != reinterpret_cast<VkDevice>(static_cast<uintptr_t>(0x1234)) ||
            device->vkPhysicalDevice != reinterpret_cast<VkPhysicalDevice>(static_cast<uintptr_t>(0x5678)) ||
            !device->vkDeviceProcAddr)
        {
            return FFX_API_RETURN_ERROR_PARAMETER;
        }

        desc->gpuMemoryUsage->totalUsageInBytes = 4096;
        return FFX_API_RETURN_OK;
    }

    if (header->type != FFX_API_QUERY_DESC_TYPE_GET_VERSIONS)
        return FFX_API_RETURN_ERROR_UNKNOWN_DESCTYPE;

    auto* desc = reinterpret_cast<ffxQueryDescGetVersions*>(header);
    if ((desc->createDescType != FFX_API_CREATE_CONTEXT_DESC_TYPE_DENOISER &&
         desc->createDescType != FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE) ||
        !desc->device || !desc->outputCount)
    {
        return FFX_API_RETURN_ERROR_PARAMETER;
    }

    const auto* device = static_cast<const VkDeviceContext*>(desc->device);
    if (device->vkDevice != reinterpret_cast<VkDevice>(static_cast<uintptr_t>(0x1234)) ||
        device->vkPhysicalDevice != reinterpret_cast<VkPhysicalDevice>(static_cast<uintptr_t>(0x5678)) ||
        !device->vkDeviceProcAddr)
    {
        return FFX_API_RETURN_ERROR_PARAMETER;
    }

    const uint64_t capacity = *desc->outputCount;
    *desc->outputCount = 1;
    if (capacity > 0)
    {
        if (desc->versionIds)
            desc->versionIds[0] = 0x80000001;
        if (desc->versionNames)
            desc->versionNames[0] = "Vulkan test provider";
    }
    return FFX_API_RETURN_OK;
}

FFX_API_ENTRY ffxReturnCode_t ffxDispatch(ffxContext*, const ffxDispatchDescHeader*)
{
    return FFX_API_RETURN_OK;
}
}
