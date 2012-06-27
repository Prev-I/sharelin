link_directories ( ${Boost_LIBRARY_DIRS} )

set (SHARELIN_SRC
		app	
		heartbeat
		trafmanager
		appdefs
		history
		contenttype
		sourcehost
		streamlog
		g2packet
		g2tools
		security
		updateswatch
		httpant
		asynchash2
		gatereactor
		uicomparers
		downloadrequest
		asyncwork
		verb
		logger
		directorywalk
		settings
		configurer
		gate
		filesystem
		g2queueinfo
		sourcehost
		asynctaskserver
		asynctask
		asynchash
		asynccopy
		telnetclient
		telnetserver
		telnettools
		uploadbuffer
		uploadfilebuffer
		uitools
		uireactor
		webuireactor
		downloadmanager
		defaultreactor
		uploadmanager
		telnetreactor
		download
		downloader
		downloader_impl
		uploader_impl
		main
		gatekeeper_impl
		uiserver
		webuiclient
		webuiserver
		io
    )

set (G2NET_SRC
		g2net/packethandler
		g2net/hubcache
		g2net/hubs
		g2net/g2packetsender
		g2net/g2packetreceiver
		g2net/node_impl
		g2net/g2sequencesender
		g2net/transceiver
		g2net/arrivalcache
		g2net/departurecache
		g2net/udp
		g2net/connector_impl
		g2net/manager
		g2net/discovery
		g2net/network
		g2net/nodeinfo
		g2net/probe
		g2net/connectorsmanager
    )

set (SHARE_SRC
		share/manager
		share/interface
		share/cache
		share/queryhashtable
		share/localqht
		share/storage
		share/syncer
		share/hasher
		share/file
		share/sharedfile
    )

set (SEARCH_SRC
		search/manager
		search/privatesearcher
		search/searcher
		search/defs
		search/freshhubs
		search/searchedhubs
		search/searchersholder
		search/searchersqueue
		search/keykeeper
		search/keygather
		search/search
		search/neighbors
		search/tools
    )

set(COMMON_SRC
		common/range
		common/segment
		common/ipsegment
		common/filerange
		common/buffer
		common/util
		common/types
		common/staticname
		common/debug
		common/ip
		common/media
		common/env
		common/guid
		common/zlib
		common/period
		common/url
		common/increment
		common/idgen
		common/foreach
		common/fio
		common/filemapptr
		common/tigertree
		common/hash/ed2khash
		common/hash/hash
		common/hash/sha1
		common/hash/ttr
		common/hash/md5
		common/hash/sboxes
		common/hash/tiger
		common/conv/hex
		common/conv/conv
		common/conv/base32
		common/conv/common
)

set (G2PACKET_SRC
		g2packet/util
		g2packet/packet
		g2packet/packettype
		g2packet/reader
		g2packet/writer
		g2packet/header
    )

set (FIO_SRC
		fio/filemap
		fio/asyncfile
		fio/partialfile
    )
set (UI_SRC
		ui/query
		ui/tag
		ui/template
		ui/sortprefs
    )

set (SETTINGS_SRC
		settings/manager
    )


add_executable (sharelin ${SHARELIN_SRC} ${G2NET_SRC} ${SHARE_SRC} ${SEARCH_SRC} ${COMMON_SRC} ${G2PACKET_SRC} ${FIO_SRC} ${UI_SRC} ${SETTINGS_SRC})

target_link_libraries ( sharelin 
		${Boost_THREAD_LIBRARY} 
		${Boost_IOSTREAMS_LIBRARY} 
		${Boost_FILESYSTEM_LIBRARY} 
		${Boost_SYSTEM_LIBRARY} 
		${ZLIB_LIBRARIES}
		)

