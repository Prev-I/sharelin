	set (HASH_SRC
			ed2khash
			hash
			sha1
			ttr
			sboxes
			tiger
	    )

	add_library (hash STATIC ${HASH_SRC})

