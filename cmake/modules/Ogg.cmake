include(FetchContent)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
FetchContent_Declare(
	libogg
	GIT_REPOSITORY https://github.com/imesense-packages/ogg.git
	GIT_TAG release/v1.3.6
)
FetchContent_MakeAvailable(libogg)
set_target_properties(ogg PROPERTIES FOLDER "3rd Party")
