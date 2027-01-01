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

#pragma once

#include "../../include/ffx_api_loader.h"

#include <string>

class ffxProviderExternal final : public ffxProvider
{
public:
    ffxProviderExternal(void* device, ffxStructType_t descType);
    ~ffxProviderExternal() override;

    ffxProviderExternal(ffxProviderExternal&& other) noexcept;
    ffxProviderExternal& operator=(ffxProviderExternal&& other) = delete;
    ffxProviderExternal(const ffxProviderExternal&) = delete;
    ffxProviderExternal& operator=(const ffxProviderExternal&) = delete;

    bool Valid() const;

    ffxReturnCode_t CreateContext(ffxContext* context, ffxCreateContextDescHeader* desc, Allocator& alloc) override;
    ffxReturnCode_t DestroyContext(ffxContext* context, Allocator& alloc) override;
    ffxReturnCode_t Configure(ffxContext* context, const ffxConfigureDescHeader* desc) const override;
    ffxReturnCode_t Query(ffxContext* context, ffxQueryDescHeader* desc) const override;
    ffxReturnCode_t Dispatch(ffxContext* context, const ffxDispatchDescHeader* desc) const override;

private:
    void* module = nullptr;
    ffxFunctions functions{};
    std::string versionName;
    bool valid = false;
};
