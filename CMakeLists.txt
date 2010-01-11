cmake_minimum_required(VERSION 2.8)

project (Sharelin)

	find_package(Boost COMPONENTS system REQUIRED)
	find_package(ZLIB REQUIRED)
	include_directories(${Boost_INCLUDE_DIRS})
	include_directories(src/commons)
	include_directories(src/tools)
	link_directories ( ${Boost_LIBRARY_DIRS} )
	add_subdirectory (src sharelin)

