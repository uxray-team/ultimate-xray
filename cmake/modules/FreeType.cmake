include(FetchContent)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
FetchContent_Declare(
	freetype
	URL https://gitlab.freedesktop.org/freetype/freetype/-/archive/VER-2-14-3/freetype-VER-2-14-3.tar.gz
	DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(freetype)

set_target_properties(freetype PROPERTIES FOLDER "3rd Party")

if(TARGET freetype)
	add_library(Freetype::Freetype ALIAS freetype)
elseif(NOT TARGET Freetype::Freetype)
	add_library(Freetype::Freetype INTERFACE IMPORTED)
	set_target_properties(Freetype::Freetype PROPERTIES
		INTERFACE_INCLUDE_DIRECTORIES "${freetype_SOURCE_DIR}/include"
		INTERFACE_LINK_LIBRARIES "freetype"
	)
endif()
