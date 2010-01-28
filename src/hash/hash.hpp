#ifndef HASH_HPP
#define HASH_HPP

#include <cstring>

namespace Hashes {

template 
<
	class HashType,
	int hash_size, 
> 
class Hash 
{
	char hash[hash_size];
	bool empty;
public:
	typedef char* iterator;
	typedef const char* const_iterator;

	iterator begin()
	{
		return hash;
	}

	const_iterator begin() const
	{
		return hash;
	}

	iterator end()
	{
		return hash + hash_size;
	}

	const_iterator end() const
	{
		return hash + hash_size;
	}

	template <class HT, int h_s> 	
	friend bool operator==(const Hash<HT, h_s>& h1, const Hash<HT, h_s>& h2);
	
	template <class HT, int h_s> 	
	friend bool operator!=(const Hash<HT, h_s>& h1, const Hash<HT, h_s>& h2);
	
	template <class HT, int h_s> 	
	friend bool operator<(const Hash<HT, h_s>& h1, const Hash<HT, h_s>& h2);
	
	Hash(const Hash<HashType, hash_size>& h) 
	{
		std::memcpy(hash, h.hash, hash_size);
		empty = h.empty;
	}
	
	void FromBytes(const char* h)
	{
		std::memcpy(hash, h, hash_size);
		empty = false;
	}

	Hash(const char* h) 
	{
		FromBytes(h);
	}

	template <typename T>
	void Assign(T iBegin, T iEnd)
	{
		for(int i = 0; i < hash_size && iBegin != iEnd; ++i, ++iBegin)
			hash[i] = *iBegin;
		if(i < hash_size)
			throw Error("Bad size");
	}

	
	Hash(): empty(true) {}
	
	
	Hash<HashType, hash_size>& operator= (const Hash<HashType, hash_size>& h) 
	{
		if(this != &h) {
			std::memcpy(hash, h.hash, hash_size);
			empty = h.empty;
		}
		
		return *this;	
	}
	
	bool Empty() const
	{
		return empty;
	}
	
	void Clear()
	{
		empty = true;
	}
	
	const byte* Get() const
	{
		return hash;
	}
	
	std::string Encode() const
	{
		return Encoding::Encode(hash, hash_size);
	}
	
	static int Size()
	{
		return hash_size;
	}
	
};	

template <class HashType, int hash_size> 
bool operator==(const Hash<HashType, hash_size>& h1, const Hash<HashType, hash_size>& h2)
{
	return h1.empty && h2.empty || memcmp(h1.hash, h2.hash, hash_size) == 0;
}

template <class HashType, int hash_size> 
bool operator!=(const Hash<HashType, hash_size>& h1, const Hash<HashType, hash_size>& h2)
{
	return !(h1 == h2);
}

template <class HashType, int hash_size> 
bool operator<(const Hash<HashType, hash_size>& h1, const Hash<HashType, hash_size>& h2)
{
	if(h1.empty && !h2.empty) 
		return true;
	if(!h1.empty && !h2.empty && std::memcmp(h1.hash, h2.hash, hash_size) < 0)
		return true;
	return false;
}

} //namespace Hashes

#endif //HASH_HPP
