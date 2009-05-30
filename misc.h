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

#ifndef MISC_H
#define MISC_H
#include <assert.h>
#include "verbose.h"
#include "settings.h"
#include "types.h"
#include <time.h>
#include <stdlib.h>
#include <sstream>
#include <string>

#include <iostream>

#ifdef DEBUG
#define TRACE(a) std::cout << a << std::endl << std::flush;
#define TRACE2(a, b) std::cout << a << b << std::endl << std::flush;
#define TRACE3(a, b, c) std::cout << a << b << c << std::endl << std::flush;
#define TRACE4(a, b, c, d) std::cout << a << b  << c << d << std::endl << std::flush;
#else
#define TRACE(a)
#define TRACE2(a, b)
#define TRACE3(a, b, c)
#define TRACE4(a, b, c, d)
#endif

#define MIN(a, b) (a < b) ? a : b;

const int64 INFINITY = 0xffffffffffffffLL;

#define MAKE_NAME(a, b, c, d, e, f, g, h) \
	(((uint64)(a))) | (((uint64)(b)) << 8) | \
	(((uint64)(c)) << 16) | (((uint64)(d)) << 24) | \
	(((uint64)(e)) << 32) | (((uint64)(f)) << 40) | \
	(((uint64)(g)) << 48) | (((uint64)(h)) << 56)

uint64 STRING_TO_NAME(const std::string& str);
std::string NAME_TO_STRING(uint64 nm);


std::string ToUpper(const std::string& str);
void PrintByte(unsigned char x);
std::string Trim(std::string s);

bool LeftMatch(const std::string& str_big, const std::string& str_small);
bool LeftMatchNoCase(const std::string& str_big, const std::string& str_small);
bool IsRemoteUIAllowed(int32 ip);
GUID GenerateGuid();
bool Compress(byte* dst, uint& dst_len, const byte* src, uint src_len);
bool Uncompress(byte* dst, uint& dst_len, const byte* src, uint src_len);
std::string AddrToStr(address4 addr);
bool IsIP(const char* s);
bool IsFileExists(const std::string& fname);
bool ParseStr(std::string str, std::string *p_param, std::string *p_val);
void SplitParams(std::string str, std::map <std::string, std::string>& p_table);
std::string itos(int i);	// convert int to string
std::string itos64(int64 i);	// convert int to string
void SplitStr(const std::string& s, std::vector<std::string>& vec, char c);
void SplitStr(const std::string& s, std::vector<std::string>& vec, const std::string& sep);
void PrintDebug(std::string s);
bool IsFloat(std::string s);
bool IsInt(std::string s);
std::string ToLower(std::string str);
bool IsUInt(std::string s);
bool IsUFloat(std::string s);
std::string IpToStr(int ip);
int StrToIp(const std::string& s);
std::string BinToHex(const byte* buf, int len);
std::string BinToBase32(const byte* buf, int len);
byte HexToByte(char c);
int HexToBin(const std::string& hex, byte* p);
int Base32ToBin(const std::string& str, byte* buf);
void ExtractKeywords(const std::string& str, std::set<std::string>& keywords);
uint32 AdaptTime(uint32 t, uint32 ts);
void PrintHex(const byte* buf, int len, bool new_line = true);
void FindFiles(const std::string& dir, std::set<std::string>& files, bool recurs, int64 min_size);
uint GenID();
int64 GetSizeValue(const char* str);
std::string HumanReadable(int64 x);
std::string DownloadInfoName(const std::string& fname);
std::string GetFileName(const std::string& pathname);
bool ValidFileName(const std::string& fname);
void DropConnection(int skt);
bool ExtractParams(const std::string& str, std::multimap<std::string, std::string>& params, char sep);
inline std::string ReadStringItem(const char*& p, char sep);
std::string DecodeURL(std::string url);
int Progress(int n, int total);
int64 FileSize(const std::string& name);
//int ReadDir (std::string, std::vector<std::string>&, std::vector<std::string>&);
class G2Packet;
class HashSHA1;
class HashTTR;
class HashMD5;
class HashED2K;
class HashBP;
void ExtractUrn(const G2Packet& urn, HashSHA1& sha1, HashTTR& ttr, HashMD5& md5, HashED2K& ed2k, HashBP& bp);
time_t Since(time_t t);

template <typename T> std::string ToString(const T& val) 
{
	std::stringstream s;
	s << val;
	return s.str();
}

#endif //MISC_H
