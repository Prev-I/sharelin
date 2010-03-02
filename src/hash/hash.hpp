#ifndef HASH_HPP
#define HASH_HPP

#include <cstring>
#include <string>
#include <bincode/bincode.hpp>

namespace Hashes {

template 
<
	class HashType,
	int hash_size, 
	class CodingPolicy
> 
class Hash 
{
public:
	template <class HT, int h_s, class CodingPolicy> 	
	friend bool operator==(const Hash<HT, h_s, CodingPolicy>& h1, const Hash<HT, h_s, CodingPolicy>& h2);
	
	template <class HT, int h_s, class CodingPolicy> 	
	friend bool operator!=(const Hash<HT, h_s, CodingPolicy>& h1, const Hash<HT, h_s, CodingPolicy>& h2);
	
	template <class HT, int h_s, class CodingPolicy> 	
	friend bool operator<(const Hash<HT, h_s, CodingPolicy>& h1, const Hash<HT, h_s, CodingPolicy>& h2);

	typedef char* iterator;
	typedef const char* const_iterator;

	Hash(): empty(true) {}
	Hash(const char* h) { FromBytes(h); }
	Hash(const Hash<HashType, hash_size>& h) 
	{
		std::memcpy(hash, h.hash, hash_size);
		empty = h.empty;
	}

	iterator begin() { return hash; }
	const_iterator begin() const { return hash; }
	iterator end() { return hash + hash_size; }
	const_iterator end() const { return hash + hash_size; }
	bool Empty() const { return empty; }
	void Clear() { empty = true; }
	static int Size() { return hash_size; }
	
	void FromBytes(const char* h)
	{
		std::memcpy(hash, h, hash_size);
		empty = false;
	}


	template <typename T>
	void Assign(T iBegin, T iEnd)
	{
		for(int i = 0; i < hash_size && iBegin != iEnd; ++i, ++iBegin)
			hash[i] = *iBegin;
		if(i < hash_size)
			throw Error("Bad size");
	}

	Hash<HashType, hash_size, CodingPolicy>& operator= (const Hash<HashType, hash_size, CodingPolicy>& h) 
	{
		if(this != &h) {
			std::memcpy(hash, h.hash, hash_size);
			empty = h.empty;
		}
		
		return *this;	
	}
	
	std::string ToString() const
	{
		return CodingPolicy::ToString(begin(), end());
	}

	void FromString(const std::string& str)
	{
		CodingPolicy::FromString(str, begin(), end());
	}
	
	
private:
	char hash[hash_size];
	bool empty;
};	

template <class HashType, int hash_size, class CodingPolicy> 
bool operator==(const Hash<HashType, hash_size, CodingPolicy>& h1, const Hash<HashType, hash_size, CodingPolicy>& h2)
{
	return h1.empty && h2.empty || memcmp(h1.hash, h2.hash, hash_size) == 0;
}

template <class HashType, int hash_size, class CodingPolicy> 
bool operator!=(const Hash<HashType, hash_size, CodingPolicy>& h1, const Hash<HashType, hash_size, CodingPolicy>& h2)
{
	return !(h1 == h2);
}

template <class HashType, int hash_size, class CodingPolicy> 
bool operator<(const Hash<HashType, hash_size, CodingPolicy>& h1, const Hash<HashType, hash_size, CodingPolicy>& h2)
{
	if(h1.empty && !h2.empty) 
		return true;
	if(!h1.empty && !h2.empty && std::memcmp(h1.hash, h2.hash, hash_size) < 0)
		return true;
	return false;
}

} //namespace Hashes

#endif //HASH_HPP
