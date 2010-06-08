	add_subdirectory (common)
	add_subdirectory (g2packet)
	add_subdirectory (ui)
	add_subdirectory (conv)
	add_subdirectory (hash)
	add_subdirectory (xml)


	link_directories (common)
	link_directories (g2packet)
	link_directories ( ${Boost_LIBRARY_DIRS} )
	link_directories (ui)
	link_directories (conv)
	link_directories (hash)
	link_directories (xml)



	set (SHARELIN_SRC
			traflimit
			udp
			arrivalcache
			departurecache
			g2packet
			dlbuffer
			hubcache
			settings
			trinternals
			downloadptr
			verbose
			filesystem
			g2search
			g2searcher
			media
			asynctaskserver
			asynctask
			asynchash
			asynccopy
			hashes
			tigertree
			sharedfileinfo
			downloaderptr
			sharecache
			sharemanager
			queryhashtable
			asyncfile
			sharedfile
			filemanager
			filemap
			structures
			uicommons
			downloadmanager
			download
			downloader
			discovery
			g2net
			g2node
			main
			gatekeeper
			fileuploader
			transceiver
			webuiserver
			webuiclient
			webuicontrol
			application
	    )


	add_executable (sharelin ${SHARELIN_SRC})
	target_link_libraries ( sharelin 
			ui 
			conv 
			common 
			g2packet 
			hash 
			xml 
			${Boost_THREAD_LIBRARY} 
			${Boost_IOSTREAMS_LIBRARY} 
			${Boost_FILESYSTEM_LIBRARY} 
			${Boost_SYSTEM_LIBRARY} 
			${ZLIB_LIBRARIES}
			)


