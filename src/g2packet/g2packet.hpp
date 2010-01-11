/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef G2PACKET_HPP
#define G2PACKET_HPP

#include "types.hpp"
#include <list>
#include <map>
#include <stdexcept>
#include "packets.hpp"
#include <boost/type_traits/is_pod.hpp>
#include "payload.hpp"
#include "packetscontainer.hpp"

namespace g2
{
	class Packet;
	

	struct ControlByte
	{
		ControlByte(){};
		ControlByte(char b) { Decode(b); }

		void Decode(char b);
		char Encode() const;
		std::size_t lengthSize;
		std::size_t nameSize;
		bool compound;
		bool bigendian;
	};

	struct PacketHeader 
	{
		bool Decode(const char* p, std::size_t maxSize);
		Packets::Type type;
		bool compound;
		bool bigEndian;
		uint32 dataSize;
		uint32 headerSize;
	};

	inline char LenLength(int len)
	{
		return ((len & 0x000000ff)>0) + ((len & 0x0000ff00)>0) + ((len & 0x00ff0000)>0);
	}

	inline char NameLength(g2::Packets::Type t)
	{
		return 	((t & 0x000000ff) > 0) + 
		((t & 0x0000ff00) > 0) + 
		((t & 0x00ff0000) > 0) + 
		((t & 0xff000000) > 0) + 
		(((t >> 32) & 0x000000ff) > 0) + 
		(((t >> 32) & 0x0000ff00) > 0) + 
		(((t >> 32) & 0x00ff0000) > 0) + 
		(((t >> 32) & 0xff000000) > 0);
	}

	class Packet 
	{
	private:
		typedef std::map<const Packet*, unsigned int> SizeCache;

		std::size_t BuildSizeCache(SizeCache& cache) const;
		void CopyFrom(const Packet& pk);

	private:
		Packets::Type type_;

	public:
		class Error: public std::runtime_error
		{
			public:
			Error(const std::string& e): std::runtime_error(e) {}
		};
		PacketsContainer packets;
		Payload payload;

		Packet();
		Packet(const Packet& pk);
		Packet(Packets::Type t);
		Packet(Packets::Type type, const char* p, std::size_t size);
		Packet& operator=(const Packet& pk);
		~Packet();
	
		Packets::Type Type() const;
	
	
		void Clear();
		void Print(int depth = 0) const;
		int Set(const char* buf, std::size_t len);

		template <typename Container>
			void Pack(Container& pk, const SizeCache& cache) const
			{
				std::size_t dataSize = 0;
				for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); ++i)
					dataSize += cache.find(&*i)->second;
				if(!packets.empty() && !payload.empty())
					++dataSize;
				dataSize += payload.size();

				byte lenLen = LenLength(dataSize);
				byte nameLen = NameLength(type_);

				byte cb = 0;
				cb |= lenLen << 6;
				cb |= (nameLen - 1) << 3;
				if(!packets.empty())
					cb |= 0x04;
				pk.push_back(cb);

				std::copy((const char*)&dataSize, (const char*)&dataSize + lenLen, std::back_inserter(pk));
	
				byte c;
				for(int i = 0; ( c = ((char*)(&type_))[i] ) && (i < 8); ++i)
					pk.push_back(c);

				for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); ++i)
					i->Pack(pk, cache);

				if(!packets.empty() && !payload.empty())
					pk.push_back(0);

				std::copy(payload.begin(), payload.end(), std::back_inserter(pk));
			}

		template <typename Container>
			void Pack(Container& pk)
			{
				SizeCache cache;
				const std::size_t size = BuildSizeCache(cache);
				pk.reserve(size);
				Pack(pk, cache);
				assert(pk.size() == size);
			}
	};
}

#endif //G2PACKET_H
