	set (HASH_SRC
			ed2khash
			hash
			sha1
			ttr
			md5
			sboxes
			tiger
	    )

	add_library (hash STATIC ${HASH_SRC})

