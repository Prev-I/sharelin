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
		tigertree
		hash/ed2khash
		hash/hash
		hash/sha1
		hash/ttr
		hash/md5
		hash/sboxes
		hash/tiger
		conv/hex
		conv/conv
		conv/base32
		conv/common
    )

add_library (common STATIC ${COMMON_SRC})

