/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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
#include "types.h"
#include <time.h>
#include <stdlib.h>
#include <sstream>
#include <string>
#include <set>
#include <map>
#include <iostream>
#include <vector>
#include "hashes.h"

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

#define MIN(a, b) (a < b) ? a : b

const int64 INFINITY = 0xFFFFFFFFFFFFll;

struct DownloadRequest 
{
	DownloadRequest(): size(0) {}
	std::string base_name;
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	Hashes::BP bp;
	uint64 size;
	std::vector<std::string> sources;
};

struct URL
{
	void Clear();
	std::string Get() const;
	std::string FormatQuery() const;
	bool FromString(std::string str);
	std::string proto;
	std::string host;
	std::string uri;
	std::string query;
	uint16 port;
};

template <typename T> std::string ToString(const T& t) {
	std::stringstream s;
	s << t;
	return s.str();
}

template <typename T> std::string Min(const T& t1, const T& t2) {
	return t1 < t2 ? t1 : t2;
}

std::string BinToHex(const byte* buf, int len);
int HexToBin(const std::string& hex, byte* p);
std::string ToUpper(const std::string& s);
std::string ToLower(std::string s);
std::string Trim(std::string s);
bool LeftMatch(const std::string& str_big, const std::string& str_small);
bool LeftMatchNoCase(const std::string& str_big, const std::string& str_small);
bool IsRemoteUIAllowed(int32 ip);
void PrintByte(unsigned char x);
GUID GenerateGuid();
bool Compress(byte* dst, uint& dst_len, const byte* src, uint src_len);
bool Uncompress(byte* dst, uint& dst_len, const byte* src, uint src_len);
std::string AddrToStr(address4 addr);
bool IsIP(const std::string& ip);
bool FileExists(const std::string& fname);
bool ParseStr(std::string str, std::string *p_param, std::string *p_val);
void SplitParams(std::string str, std::map <std::string, std::string>& p_table);
void SplitStr(const std::string& s, std::vector<std::string>& vec, char c);
void SplitStr(const std::string& s, std::vector<std::string>& vec, const std::string& sep);
void PrintDebug(std::string s);
bool IsFloat(std::string s);
bool IsInt(std::string s);
bool IsUInt(std::string s);
bool IsUFloat(std::string s);
std::string IpToStr(int ip);
int StrToIp(const std::string& s);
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
int Progress(int n, int total);
int64 FileSize(const std::string& name);
//int ReadDir (std::string, std::vector<std::string>&, std::vector<std::string>&);
class G2Packet;
void ExtractUrn(const G2Packet& urn, Hashes::SHA1& sha1, Hashes::TTR& ttr, Hashes::MD5& md5, Hashes::ED2K& ed2k, Hashes::BP& bp);
time_t Since(time_t t);
bool HashFile(const char* fname, uint64* p_size, Hashes::SHA1* p_sha1, Hashes::MD5* p_md5, Hashes::TTR* p_ttr, Hashes::BP* p_bp, Hashes::ED2K* p_ed2k, uint rate = 0);
bool ParseURL(std::string sURL, URL *pURL);
std::string RelativeName(const std::string& filename);
bool Base64ToBytes(std::string encoded, ByteVector& decoded);
std::string BytesToBase64(const ByteVector& decoded);
std::string EncodeURL(const std::string& str);
std::string DecodeURL(const std::string& str);


#endif //MISC_H
