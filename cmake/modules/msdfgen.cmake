
FetchContent_Declare(
	msdfgen
	URL https://github.com/imesense-packages/msdfgen/archive/refs/tags/v1.13.1-3.tar.gz
	DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(MSDFGEN_CORE_ONLY OFF CACHE BOOL "" FORCE)
set(MSDFGEN_USE_VCPKG OFF CACHE BOOL "" FORCE)
set(MSDFGEN_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(MSDFGEN_DISABLE_SVG ON CACHE BOOL "" FORCE)
set(MSDFGEN_GROUP_CMAKE_FOLDERS OFF CACHE BOOL "" FORCE)
set(MSDFGEN_BUILD_STANDALONE OFF CACHE BOOL "" FORCE)
set(MSDFGEN_USE_SKIA OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(MSDFGEN_DYNAMIC_RUNTIME ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(msdfgen)

set_target_properties(msdfgen-core PROPERTIES FOLDER "3rd Party")
set_target_properties(msdfgen-ext PROPERTIES FOLDER "3rd Party")

# Atlas gen
FetchContent_Declare(
	msdf-atlas-gen
	URL https://github.com/imesense-packages/msdf-atlas-gen/archive/refs/tags/v1.4-1.tar.gz
	DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(MSDF_ATLAS_BUILD_STANDALONE OFF CACHE BOOL "" FORCE)
set(MSDF_ATLAS_USE_VCPKG OFF CACHE BOOL "" FORCE)
set(MSDF_ATLAS_USE_SKIA OFF CACHE BOOL "" FORCE)
set(MSDF_ATLAS_NO_ARTERY_FONT ON CACHE BOOL "" FORCE)
set(MSDF_ATLAS_MSDFGEN_EXTERNAL ON CACHE BOOL "" FORCE)
set(MSDF_ATLAS_DYNAMIC_RUNTIME ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(msdf-atlas-gen)
set_target_properties(msdf-atlas-gen PROPERTIES FOLDER "3rd Party")

set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
