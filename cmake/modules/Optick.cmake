include(FetchContent)

FetchContent_Declare(
    Optick
    URL https://github.com/imesense-packages/optick/archive/refs/tags/v1.4.0.0-0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(OPTICK_BUILD_CONSOLE_SAMPLE OFF CACHE BOOL "" FORCE)
set(OPTICK_INSTALL_TARGETS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(Optick)

set_target_properties(OptickCore PROPERTIES FOLDER "3rd Party")
