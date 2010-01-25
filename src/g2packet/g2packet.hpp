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
#include "packettype.hpp"
#include <boost/type_traits/is_pod.hpp>
#include "payload.hpp"
#include "packetscontainer.hpp"
#include "packetheader.hpp"
#include <assert.h>

namespace G2
{
	class Packet 
	{
		public:

		class Error: public std::runtime_error
		{
			public:
			Error(const std::string& e): std::runtime_error(e) {}
		};

		Packet();
		Packet(const Packet& pk);
		Packet(PacketType::Type t);
		Packet(PacketType::Type t, const Payload& pl): type(t), payload(pl) {}
		Packet(PacketType::Type type, const char* p, std::size_t size);
		Packet& operator=(const Packet& pk);

		PacketsContainer packets;
		PacketType::Type type;
		Payload payload;
	
		void Clear();
		void Print(int depth = 0) const;
		void Assign(const char* buf, std::size_t len);

		template <typename Container>
		void Assign(const Container& cnt)
		{
			Assign(&cnt[0], cnt.size());
		}

		private:

		typedef std::map<const Packet*, unsigned int> SizeCache;

		public:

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
			byte nameLen = NameLength(type);

			byte cb = 0;
			cb |= lenLen << 6;
			cb |= (nameLen - 1) << 3;
			if(!packets.empty())
				cb |= 0x04;
			pk.push_back(cb);

			std::copy((const char*)&dataSize, (const char*)&dataSize + lenLen, std::back_inserter(pk));

			byte c;
			for(int i = 0; ( c = ((char*)(&type))[i] ) && (i < 8); ++i)
				pk.push_back(c);

			for(PacketsContainer::const_iterator i = packets.begin(); i != packets.end(); ++i)
				i->Pack(pk, cache);

			if(!packets.empty() && !payload.empty())
				pk.push_back(0);

			std::copy(payload.begin(), payload.end(), std::back_inserter(pk));
		}

		template <typename Container>
		void Pack(Container& pk) const
		{
			pk.clear();
			SizeCache cache;
			const std::size_t size = BuildSizeCache(cache);
			pk.reserve(size);
			Pack(pk, cache);
			assert(pk.size() == size);
		}

		private:

		std::size_t BuildSizeCache(SizeCache& cache) const;
		void CopyFrom(const Packet& pk);
		int Set(const char* buf, std::size_t len);
	};
}

#endif //G2PACKET_H
