include(FetchContent)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
FetchContent_Declare(
	libvorbis
	GIT_REPOSITORY https://github.com/imesense-packages/vorbis.git
	GIT_TAG default
)

FetchContent_MakeAvailable(libvorbis)

set_target_properties(vorbis PROPERTIES FOLDER "3rd Party")
set_target_properties(vorbisenc PROPERTIES FOLDER "3rd Party")
set_target_properties(vorbisfile PROPERTIES FOLDER "3rd Party")

set(Vorbis_FOUND TRUE CACHE INTERNAL "")
set(Vorbis_IN_PROGRESS FALSE CACHE INTERNAL "")