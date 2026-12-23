include(FetchContent)

FetchContent_Declare(
	freetype
	URL https://github.com/freetype/freetype/archive/refs/tags/VER-2-14-3.tar.gz
	DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(freetype)

set_target_properties(freetype PROPERTIES FOLDER "3rd Party")
