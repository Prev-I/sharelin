#ifndef HASHES_H
#define HASHES_H

#include "hash.hpp"

namespace Hashes 
{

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

struct type_sha1{};
struct type_md5{};
struct type_ttr{};
struct type_bp{};
struct type_ed2k{};

typedef Hash<type_md5, 16, GenericHex> MD5;
typedef Hash<type_ed2k, 16, GenericHex> ED2K;
typedef Hash<type_sha1, 20, GenericBase32> SHA1;
typedef Hash<type_ttr, 24, GenericBase32> TTR;
typedef Hash<type_bp, 44, BPBase32> BP;


BP ComposeBP(const SHA1& sha1, const TTR& ttr);
void DecomposeBP(const BP& bp, SHA1& sha1, TTR& ttr);

}

#endif //HASHES_H
