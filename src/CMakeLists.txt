	add_subdirectory (commons)
	add_subdirectory (misc)
	add_subdirectory (g2packet)
	add_subdirectory (ui)

	link_directories (commons)
	link_directories (misc)
	link_directories (g2packet)
	link_directories ( ${Boost_LIBRARY_DIRS} )
	link_directories (ui)

	set (SHARELIN_SRC
			discovery
			g2net
			g2node
			hubcache
			main
			netclient
			settings
			fileuploader
			transceiver
			trinternals
			verbose
			webuiserver
			webuiclient
			uiport
			uimanager
			asyncfile
			filesystem
	    )
	add_executable (sharelin ${SHARELIN_SRC})
	LINK_DIRECTORIES(${Boost_LIBRARY_DIRS})

	target_link_libraries (sharelin ui commons misc g2packet ${Boost_IOSTREAMS_LIBRARY} ${Boost_FILESYSTEM_LIBRARY} ${Boost_SYSTEM_LIBRARY} ${ZLIB_LIBRARIES})

