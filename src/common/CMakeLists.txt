	set (COMMON_SRC
			range
			filerange
			buffer
			types
			staticname
			io
			debug
			ip
			guid
			env
			zlib
			period
			time
			url
			increment
			idgen
			foreach
			fio
			filemapptr
	    )
	add_library (common STATIC ${COMMON_SRC})

