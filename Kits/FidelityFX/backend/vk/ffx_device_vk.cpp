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

#include "../../api/include/vk/ffx_api_vk.h"
#include "../../api/internal/ffx_backends.h"

#if defined(FFX_FRAMEGENERATION)
#include "../../framegeneration/include/ffx_framegeneration.h"
#include "../../framegeneration/include/vk/ffx_api_framegeneration_vk.h"
#endif // defined(FFX_FRAMEGENERATION)
#if defined(FFX_UPSCALER)
#include "../../upscalers/include/ffx_upscale.h"
#endif // defined(FFX_UPSCALER)
#if defined(FFX_DENOISER)
#include "../../denoisers/include/ffx_denoiser.h"
#endif // defined(FFX_DENOISER)

void* GetDevice(const ffxApiHeader* desc)
{
#if defined(FFX_FRAMEGENERATION)
    const ffxCreateContextDescFrameGenerationSwapChainVK* swapchainDesc = nullptr;
    const ffxQueryFrameGenerationSwapChainGetGPUMemoryUsageVKV2* gpuMemoryDesc = nullptr;
#endif
    for (const auto* it = desc; it; it = it->pNext)
    {
        switch (it->type)
        {
        case FFX_API_QUERY_DESC_TYPE_GET_VERSIONS:
        {
            return reinterpret_cast<const ffxQueryDescGetVersions*>(it)->device;
        }
#if defined(FFX_UPSCALER)
        case FFX_API_QUERY_DESC_TYPE_UPSCALE_GPU_MEMORY_USAGE_V2:
        {
            const ffxQueryDescUpscaleGetGPUMemoryUsageV2* queryDesc = reinterpret_cast<const ffxQueryDescUpscaleGetGPUMemoryUsageV2*>(it);
            return queryDesc->device;
        }
#endif //#if defined(FFX_UPSCALER)
#if defined(FFX_DENOISER)
        case FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE:
        {
            return reinterpret_cast<const ffxQueryDescDenoiserGetGPUMemoryUsage*>(it)->device;
        }
#endif //#if defined(FFX_DENOISER)
        case FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK:
        {
            ffxCreateBackendVKDesc* backendDesc = const_cast<ffxCreateBackendVKDesc*>(reinterpret_cast<const ffxCreateBackendVKDesc*>(it));
            return &backendDesc->deviceContext;
        }
#if defined(FFX_FRAMEGENERATION)
        case FFX_API_CREATE_CONTEXT_DESC_TYPE_FGSWAPCHAIN_VK:
        {
            swapchainDesc = reinterpret_cast<const ffxCreateContextDescFrameGenerationSwapChainVK*>(it);
            break;
        }
        case FFX_API_QUERY_DESC_TYPE_FRAMEGENERATIONSWAPCHAIN_GPU_MEMORY_USAGE_VK_V2:
        {
            gpuMemoryDesc = reinterpret_cast<const ffxQueryFrameGenerationSwapChainGetGPUMemoryUsageVKV2*>(it);
            break;
        }
#endif // defined(FFX_FRAMEGENERATION)
        }
    }
#if defined(FFX_FRAMEGENERATION)
    if (gpuMemoryDesc && gpuMemoryDesc->device && gpuMemoryDesc->physicalDevice)
    {
        // External providers receive a VkDeviceContext*, not a raw VkDevice.
        static thread_local VkDeviceContext gpuMemoryDeviceContext{};
        gpuMemoryDeviceContext = {gpuMemoryDesc->device, gpuMemoryDesc->physicalDevice, vkGetDeviceProcAddr};
        return &gpuMemoryDeviceContext;
    }
    if (swapchainDesc && swapchainDesc->device && swapchainDesc->physicalDevice)
    {
        static thread_local VkDeviceContext swapchainDeviceContext{};
        swapchainDeviceContext = {swapchainDesc->device, swapchainDesc->physicalDevice, vkGetDeviceProcAddr};
        return &swapchainDeviceContext;
    }
#endif
    return nullptr;
}
