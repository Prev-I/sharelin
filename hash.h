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

#ifndef HASH_H
#define HASH_H
#include <string>
#include "types.h"
class Hash{
	friend int Compare(const Hash& h1, const Hash& h2);
	byte* p_hash;
	uint size;
	
public:
	Hash(const Hash& h);
	~Hash();
	Hash(int n);
	Hash(const byte* h, int n);
	Hash& operator=(const Hash& h);
	virtual void Set(const byte* p);
	bool Empty() const;
				
	void Clear();
	const byte* Get() const;
	std::string GetHex() const;
	virtual std::string GetBase32() const;
	bool SetFromHex(const std::string& hex);
	virtual bool SetFromBase32(const std::string& base32);
};

class HashSHA1: public Hash {
public:
	static int Size();
	HashSHA1();
	HashSHA1(const byte* p_hash);
	HashSHA1(const std::string& str);
};

class HashMD5: public Hash {
public:
	static int Size();
	HashMD5();
	HashMD5(const byte* p_hash);
	HashMD5(const std::string& str);
};

class HashTTR: public Hash {
public:
	static int Size();
	HashTTR();
	HashTTR(const byte* p_hash);
	HashTTR(const std::string& str);
};

class HashED2K: public Hash {
public:
	static int Size();
	HashED2K();
	HashED2K(const byte* p_hash);
	HashED2K(const std::string& str);
};

class HashBP: public Hash
{
public:
	static int Size();
	HashBP();
	HashBP(const std::string& str);
	HashBP(const HashSHA1& sha1, const HashTTR& ttr);
	void Set(const HashSHA1& sha1, const HashTTR& ttr);
	HashSHA1 GetSHA1() const;
	HashTTR GetTTR() const;
	//static HashBP MakeBP(const HashSHA1& sha1, const HashTTR& ttr);
	HashBP(const byte* p_hash);
	virtual std::string GetBase32() const;
	virtual bool SetFromBase32(const std::string& base32);
};

struct HashSet {
	HashSHA1 sha1;
	HashMD5 md5;
	HashTTR ttr;
	HashBP bp;
	HashED2K ed2k;
};

bool operator==(const HashSHA1& h1, const HashSHA1& h2);
bool operator==(const HashMD5&  h1, const HashMD5&  h2);
bool operator==(const HashTTR&  h1, const HashTTR&  h2);
bool operator==(const HashBP&   h1, const HashBP&   h2);
bool operator==(const HashED2K& h1, const HashED2K& h2);

bool operator!=(const HashSHA1& h1, const HashSHA1& h2);
bool operator!=(const HashMD5&  h1, const HashMD5&  h2);
bool operator!=(const HashTTR&  h1, const HashTTR&  h2);
bool operator!=(const HashBP&   h1, const HashBP&   h2);
bool operator!=(const HashED2K&   h1, const HashED2K&   h2);

bool operator<(const HashSHA1& h1, const HashSHA1& h2);
bool operator<(const HashMD5&  h1, const HashMD5&  h2);
bool operator<(const HashTTR&  h1, const HashTTR&  h2);
bool operator<(const HashBP&   h1, const HashBP&   h2);
bool operator<(const HashED2K&   h1, const HashED2K&   h2);

bool HashFile(const char* fname, int64* p_size, HashSHA1* p_sha1, HashMD5* p_md5, HashTTR* p_ttr, HashBP* p_bp, HashED2K* p_ed2k, uint rate = 0);

/*class HashSHA1: public Hash
{
	SHA1Context ctx;
public:
	static const int length = 20;
	void Init();
	void Update(const byte* buf, int len);
	void Final();
	HashSHA1():Hash(length, Hash::SHA1) {}
	HashSHA1(const byte* p);
	
};

class HashMD5: public Hash
{
	md5_state_t ctx;
public:
	static const int length = 16;
	void Init();
	void Update(const byte* buf, int len);
	void Final();
	HashMD5():Hash(length, Hash::MD5) {}
	HashMD5(const byte* p);
	
};

class HashTTR: public Hash
{
	TT_CONTEXT ctx;
public:
	static const int length = 24;
	void Init();
	void Update(const byte* buf, int len);
	void Final();
	HashTTR():Hash(length, Hash::TTR) {}
	HashTTR(const byte* p);
	
};

class HashBP: public Hash
{
	HashSHA1 sha1;
	HashTTR ttr;
public:
	static const int length = 44;
	void Init();
	void Update(const byte* buf, int len);
	void Final();
	void Set(const HashSHA1& h1, const HashTTR& h2);
	HashBP():Hash(length, Hash::BP) {}
	HashBP(const byte* p);
	HashBP(const HashSHA1& hsha1, const HashTTR& httr):Hash(length, Hash::BP)
	{ 
		Set(hsha1, httr); 
	}
	
};
*/
byte HexToByte(char c);
std::string BinToHex(const byte* buf, int len);
std::string BinToBase32(const byte* buf, int len);
int HexToBin(const std::string& hex, byte* p);
int Base32ToBin(const std::string& str, byte* buf);
void ComposeHash(HashSHA1& sha1, HashTTR& ttr, HashBP& bp);

//int HashFile(const char* fname, std::vector<Hash*> hashes);

#endif //HASH_H
