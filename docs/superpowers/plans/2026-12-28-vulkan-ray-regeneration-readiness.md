# Native Linux Vulkan Ray Regeneration Readiness Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build and test a native Linux Vulkan denoiser loader/provider path that discovers a future AMD provider and otherwise returns `FFX_API_RETURN_NO_PROVIDER` cleanly.

**Architecture:** Add a small standalone CMake target for the existing API core, a Vulkan external-provider adapter using the public `ffxFunctions` ABI, and empty built-in provider selection for the denoiser-only loader. Test with a fake Vulkan denoiser provider so no AMD binary is required; add the missing denoiser device conversion separately after a failing memory-query test.

**Tech Stack:** C++20, CMake/CTest, Vulkan headers, Win32 `LoadLibrary`/`GetProcAddress`, POSIX `dlopen`/`dlsym`.

**Spec:** `docs/plans/2026-12-28-vulkan-ray-regeneration-readiness-design.md`

## Global Constraints

- Do not claim Ray Regeneration works: v2.4.0 ships no AMD Vulkan denoiser provider.
- Keep public API structs and the `ffxFunctions` ABI unchanged.
- Use `VkDeviceContext*` for Vulkan provider devices; handle both `vkDevice == VK_NULL_HANDLE` and `vkPhysicalDevice == VK_NULL_HANDLE`.
- Do not reverse engineer, disassemble, or inspect the denoiser DLL implementation.
- Do not add a DX12/Vulkan sample, shader/SPIR-V build, or algorithm implementation.
- Preserve existing Windows behavior and keep Linux-specific portability changes out of unrelated effects.

## Review Focus

- A missing provider must produce zero versions and `FFX_API_RETURN_NO_PROVIDER`, not a crash or success.
- A discoverable provider must keep its version name valid after the query returns and must not be unloaded while its context is alive.
- Provider queries must receive a valid `VkDeviceContext*`, never a raw `VkDevice`.
- A partial or corrupt provider export table must be treated as unavailable.
- Existing non-Linux builds must retain `__declspec(dllexport)` and Win32 loader behavior; compile-check Windows when a Windows toolchain is available.

---

### Task 1: Native Vulkan Loader and External Provider Plumbing

**Files:**
- Create: `Kits/FidelityFX/api/CMakeLists.txt`
- Create: `Kits/FidelityFX/api/internal/ffx_provider_default.cpp`
- Create: `Kits/FidelityFX/api/internal/vk/ffx_provider_external.h`
- Create: `Kits/FidelityFX/api/internal/vk/ffx_provider_external.cpp`
- Create: `Kits/FidelityFX/backend/vk/ffx_device_vk.cpp`
- Create: `Kits/FidelityFX/api/tests/no_provider_smoke.cpp`
- Create: `Kits/FidelityFX/api/tests/fake_denoiser_provider_vk.cpp`
- Modify: `Kits/FidelityFX/api/include/ffx_api.h`
- Modify: `Kits/FidelityFX/api/include/ffx_api_loader.h`
- Modify: `Kits/FidelityFX/api/internal/ffx_provider.h`
- Modify: `Kits/FidelityFX/backend/vk/ffx_backends_vk.cpp`

**Interfaces:**
- Produces: `class ffxProviderExternal final : public ffxProvider` with constructor `(void* device, ffxStructType_t descType)`, move construction, `bool Valid() const`, and all `ffxProvider` virtual forwarding methods.
- Produces: default `GetProvider(...)` and `GetProviderVersions(...)` overloads that call the existing inline overloads with an empty `std::span<ffxProvider* const>`.
- Produces: `void* GetDevice(const ffxApiHeader* desc)` in the new device-only translation unit, moved unchanged from `ffx_backends_vk.cpp` for this task.
- Test ABI: fake provider exports the five public `ffx*` functions and reports version ID `0x80000001`, name `"Vulkan test provider"`.

- [ ] **Step 1: Write the CMake/CTest smoke tests before the loader exists**

Create a standalone CMake project requiring C++20 and Vulkan headers. Build shared `amd_fidelityfx_loader_vk`, shared fake `amd_fidelityfx_denoiser_vk`, and one smoke executable. Register separate tests with isolated `LD_LIBRARY_PATH` values:
- `no_provider`: version count `0` and version query `FFX_API_RETURN_OK`.
- `external_provider`: version count `1`, ID `0x80000001`, name `"Vulkan test provider"`; neither test asserts memory-query behavior until Task 2.
The smoke executable also opens the loader path supplied by CTest and verifies all five `ffxFunctions` pointers resolve through `ffxLoadFunctions`.

- [ ] **Step 2: Run CMake to verify the test fails**

Run:
```bash
cmake -S Kits/FidelityFX/api -B /tmp/opencode/ffx-vk-gcc -D CMAKE_CXX_COMPILER=g++
cmake --build /tmp/opencode/ffx-vk-gcc -j4
```
Expected: FAIL because the loader target and provider adapter have not been implemented.

- [ ] **Step 3: Implement platform exports and function loading**

In `ffx_api.h`, keep `__declspec(dllexport)` on Windows and use `__attribute__((visibility("default")))` elsewhere. In `ffx_api_loader.h`, preserve Win32 `GetProcAddress` and add POSIX `dlsym` for the same five symbols. In `ffx_provider.h`, include the Vulkan adapter only for `FFX_BACKEND_VK`; retain the DX12 private-provider include behavior and add only the non-MSVC `alloca`/bounded string-copy compatibility needed by GCC and Clang.

- [ ] **Step 4: Implement empty built-in selection and the Vulkan external adapter**

Add the two default provider-selection definitions with an empty built-in span. Implement the external adapter to:
- Map effect IDs to `upscaler`, `framegeneration` (including both swapchain IDs), `denoiser`, and `radiancecache`; form `amd_fidelityfx_<name>_vk.dll` on Windows and `libamd_fidelityfx_<name>_vk.so` on POSIX. Unknown effect IDs leave the adapter invalid.
- Load all five functions and query available versions with the supplied `VkDeviceContext*`; remain invalid on load/export/query failure or zero versions.
- Own the module and copied version name, support move construction without double-unload, and forward Create/Destroy/Configure/Query/Dispatch through `ffxFunctions`.
- After successful creation, point `InternalContextHeader::provider` at the adapter; release its reference after forwarded destruction so the existing outer lifecycle frees it and unloads the module.

Move `GetDevice` unchanged into `ffx_device_vk.cpp` so the minimal loader does not link the full Vulkan backend. Keep the original full-backend translation unit free of a duplicate definition.

- [ ] **Step 5: Build and run the focused tests**

Run:
```bash
cmake --build /tmp/opencode/ffx-vk-gcc -j4
ctest --test-dir /tmp/opencode/ffx-vk-gcc --output-on-failure -R 'no_provider|external_provider'
```
Expected: both PASS; no-provider is graceful and the fake provider is discovered through the public ABI.

- [ ] **Step 6: Commit the green loader slice**

```bash
git add Kits/FidelityFX/api Kits/FidelityFX/backend/vk/ffx_backends_vk.cpp Kits/FidelityFX/backend/vk/ffx_device_vk.cpp
git commit -m "feat: add native Vulkan external provider loader"
```

### Task 2: Route Denoiser Memory Queries to the Vulkan Provider

**Files:**
- Modify: `Kits/FidelityFX/backend/vk/ffx_device_vk.cpp`
- Modify: `Kits/FidelityFX/api/tests/no_provider_smoke.cpp`
- Modify: `Kits/FidelityFX/api/tests/fake_denoiser_provider_vk.cpp`
- Test: `/tmp/opencode/ffx-vk-gcc` CTest targets from Task 1

**Interfaces:**
- Consumes: external-provider `Query` forwarding from Task 1.
- Produces: `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE` handling under `FFX_DENOISER`, returning `reinterpret_cast<const ffxQueryDescDenoiserGetGPUMemoryUsage*>(it)->device` as `void*`. The caller sets that field to a `VkDeviceContext*`.

- [ ] **Step 1: Add the failing memory-query assertions**

Extend the fake provider to answer `FFX_API_QUERY_DESC_TYPE_DENOISER_GPU_MEMORY_USAGE` with `FFX_API_RETURN_OK` and `FfxApiEffectMemoryUsage::totalUsageInBytes = 4096`. In `external_provider`, assert that result and value. Add a no-provider memory query expecting `FFX_API_RETURN_NO_PROVIDER`.

- [ ] **Step 2: Run the external-provider test to verify it fails**

Run:
```bash
cmake --build /tmp/opencode/ffx-vk-gcc -j4
ctest --test-dir /tmp/opencode/ffx-vk-gcc --output-on-failure -R external_provider
```
Expected: FAIL with memory query returning `FFX_API_RETURN_NO_PROVIDER` because `GetDevice` cannot find the denoiser device extension.

- [ ] **Step 3: Add the denoiser device conversion**

In `GetDevice`, add the `FFX_DENOISER`-guarded query case and return the descriptor's `VkDeviceContext` address. Mirror the DX12 denoiser case without changing other Vulkan query handling.

- [ ] **Step 4: Run both tests to verify the fix**

Run:
```bash
cmake --build /tmp/opencode/ffx-vk-gcc -j4
ctest --test-dir /tmp/opencode/ffx-vk-gcc --output-on-failure
```
Expected: all tests PASS; external memory usage is `4096`, no-provider remains `FFX_API_RETURN_NO_PROVIDER`.

- [ ] **Step 5: Commit the query fix and regression test**

```bash
git add Kits/FidelityFX/backend/vk/ffx_device_vk.cpp Kits/FidelityFX/api/tests
git commit -m "fix: route Vulkan denoiser memory queries"
```

### Task 3: Cross-Compiler Validation, Documentation, and PR

**Files:**
- Modify: `Kits/FidelityFX/docs/techniques/denoising.md`
- Modify: `Kits/FidelityFX/docs/getting-started/ffx-api.md` only if loader build instructions do not fit cleanly in `denoising.md`
- Test: fresh GCC and Clang build directories under `/tmp/opencode`

**Interfaces:**
- Documents the standalone configure/build/test commands and exact provider absence behavior; no runtime support claim.

- [ ] **Step 1: Validate a fresh GCC build and all tests**

Run the Task 1 configure command, build, and full `ctest --output-on-failure`. Expected: zero build errors and all tests PASS.

- [ ] **Step 2: Validate a fresh Clang build and all tests**

Run:
```bash
cmake -S Kits/FidelityFX/api -B /tmp/opencode/ffx-vk-clang -D CMAKE_CXX_COMPILER=clang++
cmake --build /tmp/opencode/ffx-vk-clang -j4
ctest --test-dir /tmp/opencode/ffx-vk-clang --output-on-failure
```
Expected: zero build errors and all tests PASS.

- [ ] **Step 3: Verify exported symbols and Windows preservation**

On each Linux build, verify the loader exports `ffxCreateContext`, `ffxDestroyContext`, `ffxConfigure`, `ffxQuery`, and `ffxDispatch`. Review the final diff to confirm Windows `__declspec`/`GetProcAddress` paths and public structs are unchanged. Run the existing Visual Studio Vulkan sample build only if a Windows/MSVC environment is available; otherwise record it as not run.

- [ ] **Step 4: Document availability and the native loader test path**

State that denoising is DX12-only in v2.4.0 because no AMD Vulkan provider ships, that the new plumbing returns `FFX_API_RETURN_NO_PROVIDER` when absent, and that a future provider must match the platform Vulkan SDK ABI. Include the standalone CMake/CTest commands without presenting the fake provider as an AMD implementation.

- [ ] **Step 5: Review, commit, push, and open the upstream PR**

Inspect `git diff upstream/main...HEAD`; only approved plumbing, tests, plan/design docs, and denoiser documentation should appear. Commit documentation, push `feat/vulkan-ray-regeneration-provider` to `origin`, open the PR against `GPUOpen-LibrariesAndSDKs/FidelityFX-SDK:main`, link #228 without auto-closing it, then comment the PR URL on #228.
