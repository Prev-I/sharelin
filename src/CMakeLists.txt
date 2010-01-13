	add_subdirectory (commons)
	add_subdirectory (misc)
	add_subdirectory (g2packet)
	add_subdirectory (ui)

	link_directories (commons)
	link_directories (misc)
	link_directories (g2packet)
	link_directories (ui)
	link_directories ( ${Boost_LIBRARY_DIRS} )

	set (SHARELIN_SRC
			discovery
			g2net
			g2node
			hubcache
			main
			netclient
			settings
			transceiver
			trinternals
			verbose
	    )
	add_executable (sharelin ${SHARELIN_SRC})
	LINK_DIRECTORIES(${Boost_LIBRARY_DIRS})

	target_link_libraries (sharelin commons misc g2packet ui ${Boost_FILESYSTEM_LIBRARY} ${Boost_SYSTEM_LIBRARY} ${ZLIB_LIBRARIES})

