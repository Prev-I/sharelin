	set (G2PACKET_SRC

			util
			packet
			packettype
			reader
			writer
			header
	    )
	add_library (g2packet STATIC ${G2PACKET_SRC})

