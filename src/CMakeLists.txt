	set (SHARELIN_SRC
			buffer
			debug
			discovery
			g2net
			g2node
			g2packet
			g2types
			hubcache
			identity
			io
			main
			misc
			netclient
			packets
			packetscontainer
			payload
			period
			settings
			staticname
			time
			transceiver
			trinternals
			types
			url
			verbose
			zlib
	    )
	add_executable (sharelin ${SHARELIN_SRC})
	LINK_DIRECTORIES(${Boost_LIBRARY_DIRS})

	target_link_libraries (sharelin ${Boost_SYSTEM_LIBRARY} ${ZLIB_LIBRARIES})

