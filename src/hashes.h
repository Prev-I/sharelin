#ifndef HASHES_H
#define HASHES_H

#include "hash.hpp"

class GenericHex
{
public:
	static std::string Encode(const byte* hash, int size);
	static bool Decode(const std::string& from, byte* hash, int size);
};

class GenericBase32 
{
public:
	static std::string Encode(const byte* hash, int size);
	static bool Decode(std::string from, byte* hash, int size);
};

class BPBase32 
{
public:
	static std::string Encode(const byte* hash, int size);
	static bool Decode(std::string from, byte* hash, int size);
};

struct hash_type_sha1{};
struct hash_type_md5{};
struct hash_type_ttr{};
struct hash_type_bp{};
struct hash_type_ed2k{};

typedef Hash<hash_type_md5, 16, GenericHex> HashMD5;
typedef Hash<hash_type_ed2k, 16, GenericHex> HashED2K;
typedef Hash<hash_type_sha1, 20, GenericBase32> HashSHA1;
typedef Hash<hash_type_ttr, 24, GenericBase32> HashTTR;
typedef Hash<hash_type_bp, 44, BPBase32> HashBP;


HashBP ComposeBP(const HashSHA1& sha1, const HashTTR& ttr);
void DecomposeBP(const HashBP& bp, HashSHA1& sha1, HashTTR& ttr);



#endif //HASHES_H
