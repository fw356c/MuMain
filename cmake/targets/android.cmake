# Android (arm64-v8a), built with the NDK's CMake toolchain (docs/build/android/README.md).
# What a target file sets is described in docs/build/README.md (Targets).
#
# The game is libmain.so and SDL libSDL3.so, which SDL's SDLActivity loads. Android has no OpenSSL or libcurl for the
# game, so saved logins and the shop's downloads are unavailable; Crypto++ and libjpeg-turbo are built from source.

set(MU_PLATFORM_SOURCES "posix")
# `char` is unsigned on ARM and signed on x86, where the client grew up: much of its code keeps -1 in a plain char
# ("no Crywolf result yet", say) and tests it below 0, which never holds on ARM. Signed, as on the desktop.
add_compile_options(-fsigned-char)
# The Classic look only: building the Enhanced look's lighting and HDR pipelines took a phone's driver about a minute
# at every start (Render/Renderer/MuRendererSDLGpu.cpp).
add_compile_definitions(MU_CLASSIC_RENDERING_ONLY)
# The game is a shared library (libmain.so), whose calls to its own functions went through the PLT, as if another
# library could replace them: 4% of a frame on a phone. They bind to the game's own functions.
add_compile_options(-fno-semantic-interposition)
add_link_options(-Wl,-Bsymbolic-functions)
set(MU_TARGET_ADAPTERS
  "Core/Platform/Adapters/UserFolderAndroid.cpp"
  "Core/Platform/Adapters/UserFilesOnDisk.cpp"
  "Core/Platform/Adapters/CredentialsUnavailable.cpp"
  "GameShop/FileDownloader/Adapters/ShopDownloadUnavailable.cpp"
  "Core/Utilities/Adapters/CpuUsageUnavailable.cpp"
  "Render/Renderer/Adapters/GpuDeviceSdlChoice.cpp"
  "Core/Utilities/Log/Adapters/LogSinksLogcat.cpp")
set(MU_TARGET_DEPENDENCIES Cryptopp TurboJPEG)
set(MU_TARGET_SYSTEM_LIBRARIES log android m dl)

set(MU_SDL_SHARED ON)
set(MU_APP_LIBRARY ON)
set(MU_APP_OUTPUT_NAME "main")

# The network library: the NativeAOT library for linux-bionic, linked by the NDK's clang. It goes into the APK's
# lib/arm64-v8a beside libmain.so, where the loader finds it by name; Android packs only lib*.so files there.
set(MU_MANAGED_LIBRARY_FILE "libMUniqueClientLibrary.so")
set(MU_MANAGED_LIBRARY_BY_NAME 1)
set(MU_DOTNET_RID "linux-bionic-arm64")
set(MU_DOTNET_PLATFORM "arm64")
set(_mu_ndk_bin "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin")
set(MU_DOTNET_EXTRA_ARGS
  "-p:ci=true"
  "-p:AssemblyName=libMUniqueClientLibrary"
  "-p:PublishAotUsingRuntimePack=true"
  "-p:CppCompilerAndLinker=${_mu_ndk_bin}/aarch64-linux-android${ANDROID_PLATFORM_LEVEL}-clang"
  "-p:ObjCopyName=${_mu_ndk_bin}/llvm-objcopy")

include(FetchContent)

# Crypto++: only the ciphers of version 14 BMD models are used (Render/Models/BmdModulusCipher.cpp). Crypto++ has no
# CMake build of its own, so its library sources are compiled here, without its assembly and SIMD paths.
FetchContent_Declare(mu_cryptopp
  URL "https://github.com/weidai11/cryptopp/archive/refs/tags/CRYPTOPP_8_9_0.tar.gz"
  SOURCE_DIR "${FETCHCONTENT_BASE_DIR}/cryptopp-include/cryptopp")
FetchContent_MakeAvailable(mu_cryptopp)
file(GLOB _mu_cryptopp_sources "${mu_cryptopp_SOURCE_DIR}/*.cpp")
foreach(_mu_test IN ITEMS test bench1 bench2 bench3 datatest dlltest fipsalgt regtest1 regtest2 regtest3 regtest4
                         validat0 validat1 validat2 validat3 validat4 validat5 validat6 validat7 validat8 validat9
                         validat10 adhoc)
  list(REMOVE_ITEM _mu_cryptopp_sources "${mu_cryptopp_SOURCE_DIR}/${_mu_test}.cpp")
endforeach()
# cpu.cpp asks Android's cpufeatures, which the NDK ships as a source.
set(_mu_cpufeatures "${CMAKE_ANDROID_NDK}/sources/android/cpufeatures")
add_library(MuDep_Cryptopp STATIC ${_mu_cryptopp_sources} "${_mu_cpufeatures}/cpu-features.c")
target_include_directories(MuDep_Cryptopp PRIVATE "${_mu_cpufeatures}")
target_compile_definitions(MuDep_Cryptopp PUBLIC CRYPTOPP_DISABLE_ASM PRIVATE NDEBUG)
set_target_properties(MuDep_Cryptopp PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(MuDep_Cryptopp PRIVATE -w)
# The game includes <cryptopp/...>: the parent of the sources, whose folder is named cryptopp.
get_filename_component(_mu_cryptopp_include "${mu_cryptopp_SOURCE_DIR}" DIRECTORY)
target_include_directories(MuDep_Cryptopp SYSTEM INTERFACE "${_mu_cryptopp_include}")
add_library(MuDep::Cryptopp ALIAS MuDep_Cryptopp)

# libjpeg-turbo's TurboJPEG API, static. Its build refuses add_subdirectory(), so it builds on its own, with the same
# NDK toolchain.
include(ExternalProject)
set(_mu_jpeg_prefix "${CMAKE_BINARY_DIR}/libjpeg-turbo")
set(_mu_jpeg_library "${_mu_jpeg_prefix}/lib/libturbojpeg.a")
if(FETCHCONTENT_SOURCE_DIR_MU_LIBJPEG_TURBO)
  set(_mu_jpeg_source SOURCE_DIR "${FETCHCONTENT_SOURCE_DIR_MU_LIBJPEG_TURBO}")
else()
  set(_mu_jpeg_source URL "https://github.com/libjpeg-turbo/libjpeg-turbo/archive/refs/tags/3.1.0.tar.gz")
endif()
ExternalProject_Add(mu_libjpeg_turbo
  ${_mu_jpeg_source}
  CMAKE_ARGS
    "-DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}"
    "-DANDROID_ABI=${ANDROID_ABI}"
    "-DANDROID_PLATFORM=${ANDROID_PLATFORM}"
    "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_INSTALL_PREFIX=${_mu_jpeg_prefix}"
    "-DCMAKE_INSTALL_LIBDIR=lib"
    "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"
    "-DENABLE_SHARED=OFF"
    "-DENABLE_STATIC=ON"
    "-DWITH_TURBOJPEG=ON"
    "-DWITH_TOOLS=OFF"
    "-DWITH_TESTS=OFF"
  BUILD_BYPRODUCTS "${_mu_jpeg_library}")
file(MAKE_DIRECTORY "${_mu_jpeg_prefix}/include")
add_library(MuDep_TurboJPEG STATIC IMPORTED GLOBAL)
set_target_properties(MuDep_TurboJPEG PROPERTIES
  IMPORTED_LOCATION "${_mu_jpeg_library}"
  INTERFACE_INCLUDE_DIRECTORIES "${_mu_jpeg_prefix}/include")
add_dependencies(MuDep_TurboJPEG mu_libjpeg_turbo)
add_library(MuDep::TurboJPEG ALIAS MuDep_TurboJPEG)
