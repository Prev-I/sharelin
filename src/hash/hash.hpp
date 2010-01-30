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
	class Encoder,
	class Decoder
> 
class Hash 
{
public:
	template <class HT, int h_s, class Encoder, class Decoder> 	
	friend bool operator==(const Hash<HT, h_s, Encoder, Decoder>& h1, const Hash<HT, h_s, Encoder, Decoder>& h2);
	
	template <class HT, int h_s, class Encoder, class Decoder> 	
	friend bool operator!=(const Hash<HT, h_s, Encoder, Decoder>& h1, const Hash<HT, h_s, Encoder, Decoder>& h2);
	
	template <class HT, int h_s, class Encoder, class Decoder> 	
	friend bool operator<(const Hash<HT, h_s, Encoder, Decoder>& h1, const Hash<HT, h_s, Encoder, Decoder>& h2);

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

	Hash<HashType, hash_size, Encoder, Decoder>& operator= (const Hash<HashType, hash_size, Encoder, Decoder>& h) 
	{
		if(this != &h) {
			std::memcpy(hash, h.hash, hash_size);
			empty = h.empty;
		}
		
		return *this;	
	}
	
	std::string ToString() const
	{
		std::string result;
		try
		{
			BinCoder::Convert<Encoder>(begin(), end(), std::back_inserter(result));
		}
		catch(BinCoder::Error&)
		{
			throw Error("Encoder error");
		}

		return result;
	}

	void FromString(const std::string& str)
	{
		std::vector<char> tmp;
		try
		{
			BinCoder::Convert<Decoder>(str.begin(), str.end(), std::back_inserter(tmp));
		}
		catch(BinCoder::Error&)
		{
			throw Error("Decoder error");
		}

		Assign(tmp.begin(), t.end());
	}
	
	
private:
	char hash[hash_size];
	bool empty;
};	

template <class HashType, int hash_size, class Encoder, class Decoder> 
bool operator==(const Hash<HashType, hash_size, Encoder, Decoder>& h1, const Hash<HashType, hash_size, Encoder, Decoder>& h2)
{
	return h1.empty && h2.empty || memcmp(h1.hash, h2.hash, hash_size) == 0;
}

template <class HashType, int hash_size, class Encoder, class Decoder> 
bool operator!=(const Hash<HashType, hash_size, Encoder, Decoder>& h1, const Hash<HashType, hash_size, Encoder, Decoder>& h2)
{
	return !(h1 == h2);
}

template <class HashType, int hash_size, class Encoder, class Decoder> 
bool operator<(const Hash<HashType, hash_size, Encoder, Decoder>& h1, const Hash<HashType, hash_size, Encoder, Decoder>& h2)
{
	if(h1.empty && !h2.empty) 
		return true;
	if(!h1.empty && !h2.empty && std::memcmp(h1.hash, h2.hash, hash_size) < 0)
		return true;
	return false;
}

} //namespace Hashes

#endif //HASH_HPP
