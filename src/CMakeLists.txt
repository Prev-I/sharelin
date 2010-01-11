	add_subdirectory (commons)
	add_subdirectory (misc)

	include_directories (commons)
	include_directories (misc)

	link_directories (commons)
	link_directories (misc)

	set (SHARELIN_SRC
			discovery
			g2net
			g2node
			g2packet
			hubcache
			main
			netclient
			packets
			packetscontainer
			payload
			settings
			transceiver
			trinternals
			verbose
	    )
	add_executable (sharelin ${SHARELIN_SRC})
	LINK_DIRECTORIES(${Boost_LIBRARY_DIRS})

	target_link_libraries (sharelin commons misc ${Boost_SYSTEM_LIBRARY} ${ZLIB_LIBRARIES})

