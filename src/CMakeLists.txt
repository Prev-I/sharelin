	add_subdirectory (commons)
	add_subdirectory (misc)
	add_subdirectory (g2packet)
	add_subdirectory (ui)
	add_subdirectory (conv)
	add_subdirectory (hash)
	add_subdirectory (xml)

	link_directories (commons)
	link_directories (misc)
	link_directories (g2packet)
	link_directories ( ${Boost_LIBRARY_DIRS} )
	link_directories (ui)
	link_directories (conv)
	link_directories (hash)
	link_directories (xml)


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
			filesystem
			g2search
			g2searcher
			media
			keykeeper
			keygather
			hashes
			tigertree
			sharedfileinfo
			sharedcache
			sharemanager
			queryhashtable
			hasher
			asyncfile
			sharedfile
			filemanager
			filemap
			g2commons
			uicommons
			downloadmanager
			download
			application
	    )


	add_executable (sharelin ${SHARELIN_SRC})
	target_link_libraries (sharelin ui conv commons misc g2packet hash xml ${Boost_IOSTREAMS_LIBRARY} ${Boost_FILESYSTEM_LIBRARY} ${Boost_SYSTEM_LIBRARY} ${ZLIB_LIBRARIES})


