cmake_minimum_required(VERSION 2.6)

project (Sharelin)

find_package(Boost COMPONENTS system filesystem iostreams thread REQUIRED)
find_package(ZLIB REQUIRED)

include_directories(${Boost_INCLUDE_DIRS})
include_directories(src/common)
include_directories(src)

set (CMAKE_BUILD_TYPE debug)
set (CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -g3 -ggdb -O0 -Wall -ansi")
set (CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2 -Wall -ansi")
set (CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall -ansi")
message ("Build type: ${CMAKE_BUILD_TYPE}")

#add_definitions(-DTIXML_USE_STL)
add_definitions(-DDEFAULT_ROOT="${CMAKE_INSTALL_PREFIX}")
add_definitions(-D_FILE_OFFSET_BITS=64)
add_definitions(-DDEBUG)

add_subdirectory (src sharelin)

install(PROGRAMS sharelin/sharelin DESTINATION bin)
install(DIRECTORY webui DESTINATION share/sharelin FILES_MATCHING 
		PATTERN "*.tpl"
		PATTERN "*.png"
		PATTERN "*.gif"
		PATTERN "*.txt"
		PATTERN "readme"
		PATTERN ".svn*" EXCLUDE
		)

add_custom_target(uninstall xargs rm < install_manifest.txt)
