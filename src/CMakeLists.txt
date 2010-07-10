add_subdirectory (common)
add_subdirectory (g2packet)
add_subdirectory (ui)
add_subdirectory (xml)


link_directories (common)
link_directories (g2packet)
link_directories ( ${Boost_LIBRARY_DIRS} )
link_directories (ui)
link_directories (conv)
link_directories (xml)



set (SHARELIN_SRC
		system
		history
		traflimit
		udp
		arrivalcache
		departurecache
		g2packet
		dlbuffer
		g2misc
		hubcache
		uicomparers
		downloadrequest
		logger
		settings
		downloadptr
		filesystem
		searchmanager
		searcher	
		media
		searchdefs
		sourcehost
		asynctaskserver
		asynctask
		asynchash
		asynccopy
		sharesync
		sharedefs
		downloaderptr
		sharecache
		sharemanager
		managedinfo
		queryhashtable
		asyncfile
		sharedfile
		filemanager
		filemap
		uicommons
		downloadmanager
		uploadmanager
		download
		downloader
		uploader_impl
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
    )


add_executable (sharelin ${SHARELIN_SRC})
target_link_libraries ( sharelin 
		ui 
		common 
		g2packet 
		xml 
		${Boost_THREAD_LIBRARY} 
		${Boost_IOSTREAMS_LIBRARY} 
		${Boost_FILESYSTEM_LIBRARY} 
		${Boost_SYSTEM_LIBRARY} 
		${ZLIB_LIBRARIES}
		)


