cmake_minimum_required(VERSION 2.6)

project (Sharelin)

	find_package(Boost COMPONENTS system filesystem iostreams thread REQUIRED)
	find_package(ZLIB REQUIRED)
	include_directories(${Boost_INCLUDE_DIRS})
        include_directories(src/commons)
        include_directories(src/misc)
        include_directories(src/g2packet)
	include_directories(src/ui)
	include_directories(src/hash)
	include_directories(src)
	SET(CMAKE_CXX_FLAGS "${CMAKE_C_FLAGS} -g -Wall")
	add_definitions(-DTIXML_USE_STL)


add_subdirectory (src sharelin)

