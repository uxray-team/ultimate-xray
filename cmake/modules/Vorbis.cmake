include(FetchContent)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
FetchContent_Declare(
	libvorbis
	GIT_REPOSITORY https://github.com/xiph/vorbis.git
#	GIT_TAG v1.3.7
)

FetchContent_MakeAvailable(libvorbis)

target_link_libraries(vorbis PUBLIC Ogg::ogg)
target_link_libraries(vorbisfile PUBLIC Ogg::ogg)
set_target_properties(vorbis PROPERTIES FOLDER "3rd Party")
set_target_properties(vorbisfile PROPERTIES FOLDER "3rd Party")

set(Vorbis_FOUND TRUE CACHE INTERNAL "")
set(Vorbis_IN_PROGRESS FALSE CACHE INTERNAL "")