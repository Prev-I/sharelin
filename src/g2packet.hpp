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
#include <vector>
#include <map>
#include <stdexcept>
#include "packets.hpp"
#include <boost/type_traits/is_pod.hpp>

namespace g2
{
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
		packets::Type type;
		bool compound;
		bool bigEndian;
		uint32 dataSize;
		uint32 headerSize;
	};

	inline char LenLength(int len)
	{
		return ((len & 0x000000ff)>0) + ((len & 0x0000ff00)>0) + ((len & 0x00ff0000)>0);
	}

	inline char NameLength(g2::packets::Type t)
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
		typedef std::list<Packet*> PacketsContainer;
		typedef std::map<const Packet*, unsigned int> SizeCache;

		std::size_t BuildSizeCache(SizeCache& cache) const;
		void CopyFrom(const Packet& pk);

		template <class T> 
		class iterator_base 
		{
		protected:
			T i;
		public:
			template <class C> 
			bool operator==(const iterator_base<C>& it) 
			{
				return i == it.i;
			}
	
			template <class C> 
			bool operator!=(const iterator_base<C>& it) 
			{
				return i != it.i;
			}

			const iterator_base& operator++()
			{
				++i;
				return *this;
			}
	
			const iterator_base operator++(int)
			{
				iterator_base tmp_i = *this;
				++i;
				return tmp_i;
			}
		};

	private:
		std::vector<char> data_;
		packets::Type type_;
		PacketsContainer children_;

	public:
		class Error: public std::runtime_error
		{
		public:
			Error(const std::string& e): std::runtime_error(e) {}
		};

		class iterator: public iterator_base<PacketsContainer::iterator> 
		{
		public:
			iterator() {};
			iterator(const PacketsContainer::iterator& ii) {i = ii;}
			Packet* operator->();
			Packet& operator*();		
		};
	
		class const_iterator: public iterator_base<PacketsContainer::const_iterator> 
		{
		public:
			const_iterator() {};
			const_iterator(const PacketsContainer::const_iterator& ii) {i = ii;}
			const Packet* operator->();
			const Packet& operator*();
		};

	public:
		Packet();
		Packet(const Packet& pk);
		Packet(packets::Type t);
		Packet(packets::Type type, const char* p, std::size_t size);
		Packet& operator=(const Packet& pk);
		~Packet();
	
		packets::Type Type() const;
		bool Has(packets::Type t) const;	
	
		char& operator[](std::size_t index);
		const char& operator[](std::size_t index) const;

		std::size_t PayloadSize() const;
		const char* PayloadData() const;
	
		iterator begin();
		iterator end();
		const_iterator begin() const;
		const_iterator end() const;

		iterator AddPacket(packets::Type t);
		iterator AddPacket(const Packet& pk);
	
		void Clear();
		void Print(int depth = 0) const;
		int Set(const char* buf, std::size_t len);

		template <typename T> 
			void Read(T iter, std::size_t nBytes, std::size_t offset = 0) const
			{
				if(nBytes + offset > data_.size())
					throw std::range_error("Bad range requested");
				std::copy(data_.begin() + offset, data_.begin() + offset + nBytes, iter);
			}
		template <class C>
			C ReadPod(std::size_t offset = 0) const
			{
				BOOST_STATIC_ASSERT(boost::is_pod<C>::value);
				C n();
				Read(static_cast<char*>(&n), sizeof(C), offset);
				return n;
			}

		template <typename T> 
			void Write(T iBegin, T iEnd)
			{
				data_.insert(data_.end(), iBegin, iEnd);
			}
		template <class C>
			void WritePod(C pod)
			{
				const char* p = (char*)(&pod);
				Write(p, p + sizeof(pod));
			}
		
		template <typename Container>
			void Pack(Container& pk, const SizeCache& cache) const
			{
				std::size_t dataSize = 0;
				for(PacketsContainer::const_iterator i = children_.begin(); i != children_.end(); ++i)
					dataSize += cache.find(*i)->second;
				if(!children_.empty() && !data_.empty())
					++dataSize;
				dataSize += data_.size();

				byte lenLen = LenLength(dataSize);
				byte nameLen = NameLength(type_);

				byte cb = 0;
				cb |= lenLen << 6;
				cb |= (nameLen - 1) << 3;
				if(!children_.empty())
					cb |= 0x04;
				pk.push_back(cb);

				std::copy((const char*)&dataSize, (const char*)&dataSize + lenLen, std::back_inserter(pk));
	
				byte c;
				for(int i = 0; ( c = ((char*)(&type_))[i] ) && (i < 8); ++i)
					pk.push_back(c);

				for(PacketsContainer::const_iterator i = children_.begin(); i != children_.end(); ++i)
					(*i)->Pack(pk, cache);

				if(!children_.empty() && !data_.empty())
					pk.push_back(0);

				std::copy(data_.begin(), data_.end(), std::back_inserter(pk));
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
