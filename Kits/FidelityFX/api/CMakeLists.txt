cmake_minimum_required(VERSION 3.15)
project(ffx_api_vk_loader LANGUAGES C CXX)

include(CTest)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)

add_library(amd_fidelityfx_loader_vk SHARED
    internal/ffx_api.cpp
    internal/ffx_assert.cpp
    internal/ffx_message.cpp
    internal/ffx_provider_default.cpp
    internal/ffx_query_fallback.cpp
    internal/vk/ffx_provider_external.cpp
    ../backend/vk/ffx_device_vk.cpp
)
target_compile_definitions(amd_fidelityfx_loader_vk PRIVATE FFX_BACKEND_VK FFX_DENOISER)
target_include_directories(amd_fidelityfx_loader_vk PRIVATE ${Vulkan_INCLUDE_DIRS})
target_link_libraries(amd_fidelityfx_loader_vk PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(amd_fidelityfx_loader_vk PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

add_library(amd_fidelityfx_denoiser_vk SHARED tests/fake_denoiser_provider_vk.cpp)
target_include_directories(amd_fidelityfx_denoiser_vk PRIVATE ${Vulkan_INCLUDE_DIRS})
set_target_properties(amd_fidelityfx_denoiser_vk PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/provider"
)

add_executable(no_provider_smoke tests/no_provider_smoke.cpp)
target_include_directories(no_provider_smoke PRIVATE ${Vulkan_INCLUDE_DIRS})
target_link_libraries(no_provider_smoke PRIVATE ${CMAKE_DL_LIBS})
set_target_properties(no_provider_smoke PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_executable(public_headers_smoke tests/public_headers_smoke.c)
target_include_directories(public_headers_smoke PRIVATE include ../denoisers/include ${Vulkan_INCLUDE_DIRS})
set_target_properties(public_headers_smoke PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(BUILD_TESTING)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/no-provider")

    add_test(NAME no_provider
        COMMAND no_provider_smoke no_provider $<TARGET_FILE:amd_fidelityfx_loader_vk>)
    set_tests_properties(no_provider PROPERTIES
        ENVIRONMENT "LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/no-provider")

    add_test(NAME external_provider
        COMMAND no_provider_smoke external_provider $<TARGET_FILE:amd_fidelityfx_loader_vk>)
    set_tests_properties(external_provider PROPERTIES
        ENVIRONMENT "LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/provider")

    add_test(NAME public_headers COMMAND public_headers_smoke)
endif()
