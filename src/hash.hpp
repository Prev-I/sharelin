#ifndef HASH_HPP
#define HASH_HPP

#include <string.h>
#include <string>

typedef unsigned char byte;

template 
<
	class HashType,
	int hash_size, 
 	class Encoding
> 
class Hash 
{
	byte hash[hash_size];
	bool empty;
public:
	template <class HT, int h_s, class E > 	
	friend bool operator==(const Hash<HT, h_s, E>& h1, const Hash<HT, h_s, E>& h2);
	
	template <class HT, int h_s, class E > 	
	friend bool operator!=(const Hash<HT, h_s, E>& h1, const Hash<HT, h_s, E>& h2);
	
	template <class HT, int h_s, class E > 	
	friend bool operator<(const Hash<HT, h_s, E>& h1, const Hash<HT, h_s, E>& h2);
	
	Hash(const Hash<HashType, hash_size, Encoding>& h) 
	{
		memcpy(hash, h.hash, hash_size);
		empty = h.empty;
	}
	
	Hash(const std::string& h) 
	{
		Decode(h);
	}
	
	Hash(const byte* h) 
	{
		Set(h);
	}
	
	Hash(): empty(true) {}
	
	
	Hash<HashType, hash_size, Encoding>& operator= (const Hash<HashType, hash_size, Encoding>& h) 
	{
		if(this != &h) {
			memcpy(hash, h.hash, hash_size);
			empty = h.empty;
		}
		
		return *this;	
	}
	
	void Set(const byte* h) 
	{
		memcpy(hash, h, hash_size);
		empty = false;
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
	
	bool Decode(const std::string& from)
	{
		empty = !Encoding::Decode(from, hash, hash_size);
		return !empty;
	}
	
	static int Size()
	{
		return hash_size;
	}
	
};	

template <class HashType, int hash_size, class Encoding> 
bool operator==(const Hash<HashType, hash_size, Encoding>& h1, const Hash<HashType, hash_size, Encoding>& h2)
{
	return h1.empty && h2.empty || memcmp(h1.hash, h2.hash, hash_size) == 0;
}

template <class HashType, int hash_size, class Encoding> 
bool operator!=(const Hash<HashType, hash_size, Encoding>& h1, const Hash<HashType, hash_size, Encoding>& h2)
{
	return !(h1 == h2);
}

template <class HashType, int hash_size, class Encoding> 
bool operator<(const Hash<HashType, hash_size, Encoding>& h1, const Hash<HashType, hash_size, Encoding>& h2)
{
	if(h1.empty && !h2.empty) 
		return true;
	if(!h1.empty && !h2.empty && memcmp(h1.hash, h2.hash, hash_size) < 0)
		return true;
	return false;
}

#endif //HASH_HPP
