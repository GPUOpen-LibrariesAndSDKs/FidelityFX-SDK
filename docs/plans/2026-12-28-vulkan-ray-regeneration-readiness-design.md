# Vulkan Ray Regeneration readiness

**Issue:** GPUOpen-LibrariesAndSDKs/FidelityFX-SDK#228  
**Status:** approved for implementation planning  
**Date:** 2026-12-28

## Goal

Build and test a native Linux Vulkan FidelityFX loader shim that routes Ray Regeneration's GPU-memory query correctly, documents its device contract, and disables the effect cleanly while no official denoiser provider exists.

This is an ABI-safe loader/backend plumbing change, not an independent denoiser or a claim of working Vulkan Ray Regeneration.

## Non-goals

- Reverse engineer, translate, or redistribute the DX12 denoiser implementation.
- Add an unshipped Vulkan provider or substitute another denoising algorithm.
- Port the DX12 path-tracing sample to Vulkan.
- Change public descriptor IDs or existing structure layouts.
- Remove DX12-only runtime requirements or unsupported-platform notices.
- Add a broad cross-platform build system for unrelated effects or backends.

## Current behavior

The common FidelityFX API already defines `FFX_API_EFFECT_ID_DENOISER`, the denoiser memory-query descriptor, and the Vulkan backend interface. A Vulkan caller chains `ffxCreateBackendVKDesc` behind `ffxQueryDescDenoiserGetGPUMemoryUsage`; for Vulkan, its device pointer refers to `VkDeviceContext`.

The Vulkan backend's `GetDevice()` lacks a case for `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE`, so it returns `FFX_API_RETURN_ERROR` before the loader can service the query. The DX12 backend has the corresponding case.

The API loader helper currently rejects non-Windows builds, and `FFX_API_ENTRY` uses `__declspec(dllexport)`. The SDK has Visual Studio projects but no supported native Linux API-loader build. These prevent compiling and exercising the plumbing on Linux.

No official Vulkan denoiser provider ships in SDK 2.4.0. The documented runtime remains Windows 11, DirectX 12, Shader Model 6.6, and RDNA4 or newer.

## Design

### Vulkan query routing

In `Kits/FidelityFX/backend/vk/ffx_backends_vk.cpp`, handle `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE` in `GetDevice()` when `FFX_DENOISER` is enabled. Return the descriptor's device as `VkDeviceContext*`, using the established Vulkan context-conversion pattern and mirroring DX12 query coverage.

Use the existing `ffxCreateBackendVKDesc` chain. Do not add denoiser-specific Vulkan public structures.

### Native Linux loader portability

Add a focused CMake build for the Vulkan loader and its required common/Vulkan sources. Produce a conventionally named Linux shared library with denoiser declarations enabled, without building DX12 or unrelated effects.

Make the minimum portability changes needed for Linux:

- Give exported API symbols default ELF visibility while retaining Windows `__declspec(dllexport)` behavior.
- Support `dlsym` in `ffxLoadFunctions`; callers remain responsible for opening and closing the module with `dlopen`/`dlclose`.
- Guard or replace Windows-only dependencies only where the selected Linux Vulkan source set requires it.

Keep changes scoped to the common API and Vulkan backend. Do not present this as Linux support for DX12, frame generation, or every FidelityFX effect.

### Public documentation

Update `ffxQueryDescDenoiserGetGPUMemoryUsage::device` in `ffx_denoiser.h` and the denoising API guide to distinguish DX12 `ID3D12Device*` from Vulkan `VkDeviceContext*`.

Document the Linux loader build command, required Vulkan development package, output library, and no-provider limitation. Keep Ray Regeneration's platform requirements unchanged so the plumbing is not mistaken for a shipped provider.

### Missing-provider behavior

Preserve existing no-provider semantics. Version enumeration may return zero versions, and creation without a compatible provider returns `FFX_API_RETURN_NO_PROVIDER`. Integrations must treat that result as Ray Regeneration unavailable and continue with the effect disabled. No fallback denoiser is substituted.

Do not add Vulkan denoiser provider copy/install rules or package entries. AMD's signed binaries remain unchanged.

## Verification

### Linux

1. Configure and build the new Vulkan loader with GCC.
2. Repeat with Clang.
3. Compile a small consumer against the public C and C++ declarations.
4. Load the resulting `.so` with `dlopen`, resolve the API through `ffxLoadFunctions`, and run a denoiser query with a valid `VkDeviceContext` chain but no denoiser provider.
5. Verify the query reaches provider selection and returns `FFX_API_RETURN_NO_PROVIDER`, rather than the generic error caused by missing device conversion. Verify version enumeration reports no available denoiser provider and no denoiser is initialized.

Use Vulkan development files already available on the build host. No GPU dispatch or end-to-end denoising claim will be made.

### Windows

Build the affected Vulkan and DX12 Visual Studio configurations as regression checks when the Windows environment and dependencies are available. If Windows validation cannot be run here, report that limitation and request CI coverage rather than claiming it passed.

## Deliverables

- Focused Linux portability and Vulkan denoiser query-routing changes.
- Minimal CMake target and a repeatable no-provider smoke test.
- Matching public-header and build/API documentation.
- Verification results with platform and provider limitations stated explicitly.
- A pull request to the upstream FidelityFX SDK referencing issue #228 after validation.
