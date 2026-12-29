# Vulkan Ray Regeneration readiness

**Issue:** GPUOpen-LibrariesAndSDKs/FidelityFX-SDK#228  
**Status:** implementation-ready design  
**Date:** 2026-12-28

## Goal

Prepare the existing Vulkan FidelityFX API backend for Ray Regeneration's GPU-memory query and document the device contract, while preserving current unsupported-platform behavior until AMD supplies an official denoiser provider.

This is an ABI-safe shim/plumbing change, not an independent denoiser or a claim of Vulkan Ray Regeneration support.

## Non-goals

- Reverse engineer, translate, or redistribute the DX12 denoiser implementation.
- Add an unshipped Vulkan provider or substitute another denoising algorithm.
- Port the DX12 path-tracing sample to Vulkan.
- Change public descriptor IDs, structure layouts, or loader behavior.
- Remove DX12-only runtime requirements or unsupported-platform notices.

## Current behavior

The common FidelityFX API already defines `FFX_API_EFFECT_ID_DENOISER`, the denoiser memory-query descriptor, and the Vulkan backend interface. A Vulkan caller can chain `ffxCreateBackendVKDesc` behind `ffxQueryDescDenoiserGetGPUMemoryUsage`, and AMD documents that the device pointer refers to `VkDeviceContext` for Vulkan.

The Vulkan backend's `GetDevice()` conversion lacks a case for `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE`. Consequently, the backend returns `FFX_API_RETURN_ERROR` before the loader can service this query. The DX12 backend already has the corresponding query case.

No official Vulkan denoiser provider is present in SDK 2.4.0. The documented runtime remains Windows 11, DirectX 12, Shader Model 6.6, and RDNA4 or newer.

## Design

### Backend query routing

In `Kits/FidelityFX/backend/vk/ffx_backends_vk.cpp`, handle `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE` in `GetDevice()`. Return the descriptor's `device` field as `VkDeviceContext*`, matching the existing Vulkan frame-generation memory-query pattern and the DX12 denoiser coverage.

Do not add denoiser-specific Vulkan public structures. Existing callers populate the standard `ffxCreateBackendVKDesc` chain and `VkDeviceContext`, then issue a null-context denoiser memory query as with other effects.

### Public documentation

Update the `ffxQueryDescDenoiserGetGPUMemoryUsage::device` comment in `Kits/FidelityFX/denoisers/include/ffx_denoiser.h` and the corresponding denoising API guide to distinguish:

- DX12: `ID3D12Device*`.
- Vulkan: `VkDeviceContext*`.

Keep the platform support statements unchanged so the corrected plumbing is not mistaken for a shipped provider.

### Missing-provider behavior

Preserve the loader's existing no-provider contract. Version enumeration may produce zero versions, and creation without a compatible provider returns `FFX_API_RETURN_NO_PROVIDER`. Integrations must treat that result as Ray Regeneration being unavailable and continue with the effect disabled. There is no fallback denoiser.

Do not add Vulkan denoiser DLL copy rules, generated package entries, or provider declarations. Source builds receive the query-routing fix; AMD's existing signed loader binary remains byte-for-byte unchanged.

## Verification

On Windows with Visual Studio 2022 and the required SDK dependencies:

1. Build the Vulkan API/backend configuration that compiles `ffx_backends_vk.cpp`.
2. Build the DX12 API/backend configuration as a regression check.
3. Compile a small external C/C++ consumer against the public denoiser descriptor and Vulkan backend declaration.
4. Run a focused no-provider smoke check against a locally built Vulkan loader. Confirm that absence of the denoiser provider is reported cleanly and does not initialize or substitute a denoiser.
5. If the shipped signed loader is tested instead of a locally built loader, report that the binary does not contain this source change; do not claim its behavior validates the fix.

No end-to-end denoising or runtime-provider claim is possible until AMD publishes a Vulkan denoiser provider.

## Deliverables

- One focused source fix.
- Matching public-header and denoising-guide documentation.
- Verification results with environment and provider limitations stated explicitly.
- A pull request to the upstream FidelityFX SDK referencing issue #228, after validation.
