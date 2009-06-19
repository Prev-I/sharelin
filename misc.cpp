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
#include "misc.h"
#include <zlib.h>
#include <fstream>
#include <sstream>
#include <arpa/inet.h>
#include "base32.h"
#include "dirent.h"
#include <sys/stat.h>
#include <fcntl.h>
#include "settings.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <algorithm>
#include "g2packet.h"
#include "hash.h"
extern Settings settings;

int Progress(int n, int total)
{
	return total == 0 ? 0 : 100 * n / total;
}

uint64 STRING_TO_NAME(const std::string& str)
{
	assert(str.size() <= 8);
	
	uint64 x = 0;
	
	for(uint i = 0; i < str.size(); i++) 
		((char*)(&x))[i] = unsigned(str[i]);
	
	return x;
}

std::string NAME_TO_STRING(uint64 nm)
{
	char c;
	std::string s;
	
	for(int i = 0; ( c = ((char*)(&nm))[i] ) && (i < 8); i++)
		s += c;
	
	return s;
}


std::string DownloadInfoName(const std::string& fname)
{
	return settings.general.incomplete_folder + "/inf/" + fname;
}

std::string GetFileName(const std::string& pathname)
{
	std::string::size_type pos = pathname.find_last_of('/');
	if(pos == std::string::npos) return pathname;
	return pathname.substr(pos + 1);
}

void PrintByte(unsigned char x)
{
	unsigned char p = 128;
	while(p){
		std::cout << ((x & p)?1:0);
		p >>= 1;
	}
}

int64 FileSize(const std::string& name)
{
	int fd = open(name.c_str(), O_RDONLY);
	int64 size = -1;
	if( fd >= 0 ) {
		size = lseek(fd, 0, SEEK_END);
		close(fd);
	}
	return size;
}

bool IsRemoteUIAllowed(int32 ip)
{
	IpRanges::iterator i;
	for(i = settings.net.remote_ui_ranges.begin(); i != settings.net.remote_ui_ranges.end(); i++) {
		if(!i->first) return true;
		if(!i->second && ip == i->first) return true;
		if(i->second && ip >= i->first && ip <= i->second) return true;
	}
	
	return false;
}

std::string Trim(std::string s)
{
	const char* p = s.c_str();

	int l = 0;
	while(*(p + l) && *(p + l) <= 32) l++;
	
	int r = s.size();
	while(r && *(p + r) <= 32) r--;
	
	if(r < l) return std::string();
	else return s.substr(l, r - l + 1);

/*	l = s.find_first_not_of(' ');
	if(l != std::string::npos) s.erase(0, l);;
	r = s.find_last_not_of(' ');
	if(r != std::string::npos) s = s.erase(r + 1);
	return s;
*/	
}

uint32 AdaptTime(uint32 t, uint32 ts)
{
	if(uint32( time(0) ) > ts) return t + (uint32( time(0) ) - ts);
	return t - (ts - uint32( time(0) ) );
}

void DropConnection(int skt)
{
	sockaddr_in sa;
	socklen_t sin_size = sizeof(sockaddr_in);
	int s = accept(skt, (struct sockaddr *) &sa, &sin_size);
	
	if(s >= 0) 
		close(s);
}


GUID GenerateGuid()
{
	GUID guid;
	for(int i = 0; i < 16; i++) guid.bytes[i] = rand()%256;
	return guid;
}

bool Compress(byte* dst, uint& dst_len, const byte* src, uint src_len) 
{
	uLongf long_dest_len = dst_len;
	int r = compress((Bytef*)dst, &long_dest_len, (Bytef*)src, (uLongf)src_len);
	dst_len = long_dest_len;
	return r == Z_OK;
	
}

bool Uncompress(byte* dst, uint& dst_len, const byte* src, uint src_len) 
{
	uLongf long_dest_len = dst_len;
	int r = uncompress((Bytef*)dst, &long_dest_len, (Bytef*)src, (uLongf)src_len);
	dst_len = long_dest_len;
	return r == Z_OK;
}

std::string AddrToStr(address4 addr){
	char s[500];
	byte *i = (byte*)&addr.ip;
	sprintf(s, "%d.%d.%d.%d:%d", i[0], i[1], i[2], i[3], addr.port);
	return s;
	
}

bool IsIP(const char* s) {
	unsigned int a, b, c, d;
	int n = sscanf(s, "%u.%u.%u.%u", &a, &b, &c, &d);
	return n == 4 && a <= 255 && b <= 255 && c <= 255 && d <= 255;
	
/*	int len = strlen(s);
	if(len > 16) return false;
	char rank[4];
	for(int i = 0; i < 4; i++) {
		if(len == 0) return false;
		int pos = 0;
		while(*(s + pos) != '.' && *(s + pos) != 0) {
			if( !isdigit(*(s + pos)) ) return false;
			pos++;
		}
		if (pos > 3 || pos == 0) return false;
		memcpy(rank, s, pos);
		rank[pos] = 0;
		int x = atoi(rank);
		if(x > 255) return false;
		s += pos + 1;
		len -= pos;
	}
	return true;
	*/
}

bool FileExists(const std::string& fname){
	std::fstream f;
	f.open(fname.c_str(), std::ifstream::in);
	f.close();
	return !f.fail();
}

bool ParseStr(std::string str, std::string *p_param, std::string *p_val)
{
	std::string::size_type i = str.find(':');
	if (i == std::string::npos) return false;
	
	*p_param = str.substr(0, i);
	*p_val = str.substr(i + 2);
	return true;
}

void SplitParams(std::string str, std::map <std::string, std::string>& p_table){
	
	std::string::size_type c = 0;
	std::string::size_type n;
	std::string param, val;
	while(true){
		n = str.find("\r\n", c);
		if (n == std::string::npos || c == n) break;
		if(ParseStr(str.substr(c, n - c), &param, &val))
			p_table[param] = val;
		c = n + 2;
	}
	
}

void FindFiles(const std::string& dir, std::set<std::string>& files, bool recurs, int64 min_size)
{
	struct dirent **diritems;
	int n = scandir(dir.c_str(), &diritems, 0, alphasort);
	if(n < 0) {
//		verb.Fixme("FIXME: Cant read dir: " + dir);
		return;
	} 
//	verb.Print("Looking at " + dir + ": " + itos(n - 2) + " item(s) found.");
	for(int i = 0; i < n; i++) {
		dirent* p_item = diritems[i];
		if(strcmp(p_item->d_name, ".") == 0 || strcmp(p_item->d_name, "..") == 0) continue;
		std::string name = dir + "/" +  std::string(p_item->d_name);
		struct stat stbuf;
		if( stat(name.c_str(), &stbuf) < 0 ) {
//			verb.Fixme("Can't stat: " + name);
			free(diritems);
			return;
		}
		if( S_ISDIR(stbuf.st_mode) && recurs) {
			FindFiles(name, files, recurs, min_size);
		}
		if( S_ISREG(stbuf.st_mode) && stbuf.st_size >= min_size) {
			if(FileExists(name))
				files.insert(name);
		}
	}
	free(diritems);
}

void SplitStr(const std::string& s, std::vector<std::string>& vec, char c){
	SplitStr(s, vec, std::string(1, c));
}

std::string ToUpper(std::string s)
{
	std::transform(s.begin(), s.end(), s.begin(), ::toupper);
	return s;
}

void ExtractKeywords(const std::string& str, std::set<std::string>& keywords)
{
	if(str.size() < 3) return;
	char* buf = new char[str.size()];
	std::string::const_iterator i = str.begin();
	int n = 0;
	int max_len = 0;
	for(;;) {
		if(i == str.end() || !isalnum(*i)) {
			if(n > max_len) max_len = n;
			if(n > 1 || (n == 1 && isdigit(buf[0]))) keywords.insert(std::string(buf, n));
			if(i == str.end()) break;
			n = 0;
		} 
		else {
			buf[n++] = *i;
		}
		i++;
		
	}
	//sort(vec.begin(), vec.end(), CompareNames);
	//if(vec.size() > 0)
	//	if(vec[0].size() < 3)
	//		vec.clear();
	delete[] buf;
	if(max_len < 3) keywords.clear();
}

void SplitStr(const std::string& s, std::vector<std::string>& vec, const std::string& sep){
	std::string::size_type w = 0, i;
	if(s.find(sep) == 0) w = sep.size();
	if(w >= s.size()) return;
	for(;;)
	{
		i = s.find(sep, w);
		if(i == std::string::npos){
			vec.push_back(s.substr(w));
			return;
		}
		vec.push_back(s.substr(w, i - w));
		w = i + sep.size();
	}
}

void PrintDebug(std::string s)
{
	for(std::string::size_type i = 0; i < s.size(); i++){
		char c = s[i];
		if(isalnum(c)) std::cout << c;
		else 
			printf("(%02X)", (uint8_t)c);
	} 
}

void PrintHex(const byte* buf, int len, bool new_line)
{
	for(int i = 0; i < len; i++){
		printf("%02X ", buf[i]);
	} 
	
	if(new_line) std::cout << std::endl;
}

bool IsFloat(std::string s)
{
	double d;
	return sscanf(s.c_str(), "%lf", &d) == 1;
/*	if(s.empty()) return false;
	std::string::size_type i = 0;
	if(s[0] == '-'){
		i++;
		if(s.size() == 1) return false;
	}
	bool dot = false;
	for(; i < s.size(); i++){
		if(s[i] == '.'){
			if(dot || i == s.size() - 1) return false;
			dot = true;
			continue;
		}
		if(!isdigit(s[i])) return false;
	}
	return true;
*/	
}

bool IsInt(std::string s)
{
	int x;
	return sscanf(s.c_str(), "%d", &x) == 1;
/*	if(s.empty()) return false;
	std::string::size_type i = 0;
	if(s[0] == '-'){
		i++;
		if(s.size() == 1) return false;
	}
	for(; i < s.size(); i++){
		if(!isdigit(s[i])) return false;
	}
	return true;
*/
}

std::string ToLower(std::string s){ //TODO utf8
	std::transform(s.begin(), s.end(), s.begin(), ::tolower);
	return s;
}

bool IsUInt(std::string s)
{
	unsigned int x;
	return sscanf(s.c_str(), "%u", &x) == 1;
	
/*	if(s.empty()) return false;
	std::string::size_type i = 0;
	for(; i < s.size(); i++){
		if(!isdigit(s[i])) return false;
	}
	return true;
	*/
}

bool IsUFloat(std::string s)
{
	double d;
	return sscanf(s.c_str(), "%lf", &d) == 1 && d >= 0;
/*
	if(s.empty()) return false;
	std::string::size_type i = 0;
	bool dot = false;
	for(; i < s.size(); i++){
		if(s[i] == '.'){
			if(dot || i == s.size() - 1) return false;
			dot = true;
			continue;
		}
		if(!isdigit(s[i])) return false;
	}
	return true;
	*/
}

std::string IpToStr(int ip)
{
	char s[16];
	unsigned char* i = (unsigned char*) &ip;
	sprintf(s, "%d.%d.%d.%d", i[0], i[1], i[2], i[3]);
	return std::string(s);	//return std::string(inet_ntoa(ip));
}

int StrToIp(const std::string& s)
{
	if(IsIP(s.c_str())) return inet_addr(s.c_str());
	else return 0;
/*	
	std::vector<std::string> ranks;
	SplitStr(s, ranks, ".");
	if(ranks.size() != 4) return 0; // if not 4 ranks
	
	std::vector<std::string>::iterator i;
	for(i = ranks.begin(); i != ranks.end(); i++){ //for every rank
		if(i->size()==0 || i->size()>3) return 0; //if rank is zero len or >3
		for(uint j = 0; j < i->size(); j++) //for every digit
			if(!isdigit((*i)[j])) return 0; //if not digit
		
	}
	return inet_addr(s.c_str());
	*/
}

std::string BinToHex(const byte* buf, int len)
{
	const char* digits = "0123456789abcdef";
	const byte* p = buf;
	std::string hex;
	hex.resize(len * 2);
	for(int i = 0; i < len; i++, p++)
	{
		hex[2*i] = digits[((*p) & 0xf0)>>4];
		hex[2*i + 1] = digits[(*p) & 0x0f];
	}
	return hex;
}

std::string BinToBase32(const byte* buf, int len)
{
	int sz = len * 8;
	if(len % 5) sz = sz / 5 + 1;
	else sz /=5;
	
	char* p = base32_encode(buf, len, 0);
	std::string tmp(p, sz);
	free(p);
	return tmp;
}

byte HexToByte(char c)
{
	switch(c){
		case '0': return 0;
		case '1': return 1;
		case '2': return 2;
		case '3': return 3;
		case '4': return 4;
		case '5': return 5;
		case '6': return 6;
		case '7': return 7;
		case '8': return 8;
		case '9': return 9;
		case 'a': case 'A': return 10;
		case 'b': case 'B': return 11;
		case 'c': case 'C': return 12;
		case 'd': case 'D': return 13;
		case 'e': case 'E': return 14;
		case 'f': case 'F': return 15;
	}
	return 0xff;
}

int HexToBin(const std::string& hex, byte* p)
{
	int size = hex.size() / 2;
	for(int i = 0; i < size; i++, p++)
	{
		byte b1 = HexToByte(hex[2*i]);
		byte b2 = HexToByte(hex[2*i + 1]);
		if(b1 == 0xff || b2 == 0xff)
			return 0;
		*p = (b1 << 4) | b2; //TODO error check
	}
	return size;
}

int Base32ToBin(const std::string& str, byte* buf)
{
	std::string s = str;
	while(s.size() % 8 != 0) s += "A";
	int sz = (s.size() * 5) / 8;
	char* p = base32_decode(s.c_str(), s.size());
	if(p == 0) return -1;
	memcpy(buf, p, sz);
	free(p);
	return sz;
}

bool ValidFileName(const std::string& fname)
{
	return strpbrk(fname.c_str(), "/\\?<>*|") == NULL;
}

uint GenID()
{
	static uint id = 1; //id == 0 is reserved to indicate bad result
	if(id == 0) id++; //if we ever reach infinity
	return id++;
}

std::string HumanReadable(int64 x)
{
	///const int64 GB_MAX = 1024LL * 1024LL * 1024LL * 1024LL;
	std::string format;
	long double y = x;
	char buf[20];
	memset(buf, 0, 20);
	if(x < 1000) sprintf(buf, "%llu B", x);
	else if (x < 1024*1024) sprintf(buf, "%0.2Lf KB", y / 1024);
	else if (x < 1024*1024*1024) sprintf(buf, "%0.2Lf MB", y / (1024 * 1024));
	else sprintf(buf, "%0.2Lf GB", y / (1024 * 1024 * 1024));
	return std::string(buf);
}

int64 GetSizeValue(const char* str) 
{
	int64 val;
	if(sscanf(str, "%llu", &val) != 1) return -1;
	
	if(strstr(str, "kb")) return val * 1024;
	else if(strstr(str, "mb")) return val * 1024 * 1024;
	
	return val;
}

bool LeftMatch(const std::string& str_big, const std::string& str_small)
{
	if(str_big.size() < str_small.size()) return false;
	
	return str_big.compare(0, str_small.size(), str_small) == 0;
}

bool LeftMatchNoCase(const std::string& str_big, const std::string& str_small)
{
	if(str_big.size() < str_small.size()) return false;
	
	return ToLower(str_big).compare(0, str_small.size(), ToLower(str_small)) == 0;
}

inline std::string ReadStringItem(const char*& p, char sep) 
{
	while(*p == sep) p++; //Skip spaces
	bool subtext = *p == '"';
	
	if(subtext) p++;
	
	std::string s;
	
	//while not end of string and *p != separator 
	while(*p) {
		if(*p == '\\' && *(p + 1)) //if backslash, use the symbol after it
			s += *(++p);
		else
			s += *p;
		
		p++;
		
		if(*p == 0) break;
		
		if(subtext && *p == '"') {
			p++;
			break;
		}
		
		if(!subtext && (*p == sep || *p == '='))
			break;
	}
	
	while(*p == sep) p++; //Skip spaces
	
	return s;
}

std::string DecodeURL(std::string url)
{
	std::string::size_type pos = url.find("%");
	while(pos != std::string::npos) {
		if(pos + 3 > url.size()) break;
		std::string seq = ToLower(url.substr(pos + 1, 2));
		char ch = 0;
		HexToBin(seq, (byte*) &ch);
		url.replace(pos, 3, 1, ch);
		pos = url.find("%", pos + 1);
	}
	
	pos = url.find("+");
	while(pos != std::string::npos) {
		url.replace(pos, 1, " ");
		pos = url.find("+", pos + 1);
	}
	
	return url;
}

void ExtractUrn(const G2Packet& urn, HashSHA1& sha1, HashTTR& ttr, HashMD5& md5, HashED2K& ed2k, HashBP& bp)
{
	if(urn.PayloadSize() < 16) G2Packet::BadPacket();
							
	if(memcmp(urn.PayloadData(), "sha1\0", 5) == 0 && urn.PayloadSize() == 5 + HashSHA1::Size())
		sha1 = HashSHA1(urn.PayloadData() + 5);
	if(memcmp(urn.PayloadData(), "ttr\0", 4) == 0 && urn.PayloadSize() == 4 + HashTTR::Size())
		ttr = HashTTR(urn.PayloadData() + 4);
	if(memcmp(urn.PayloadData(), "tree:tiger/\0", 12) == 0 && urn.PayloadSize() == 12 + HashTTR::Size())
		ttr = HashTTR(urn.PayloadData() + 12);
	if(memcmp(urn.PayloadData(), "bp\0", 3) == 0 && urn.PayloadSize() == 3 + HashBP::Size())
		bp = HashBP(urn.PayloadData() + 3);
	if(memcmp(urn.PayloadData(), "md5\0", 4) == 0 && urn.PayloadSize() == 4 + HashMD5::Size())
		md5 = HashMD5(urn.PayloadData() + 4);
	if(memcmp(urn.PayloadData(), "ed2k\0", 5) == 0 && urn.PayloadSize() == 5 + HashED2K::Size())
		ed2k = HashED2K(urn.PayloadData() + 5);
	
}

time_t Since(time_t t)
{
	assert(time(0) >= t);
	return time(0) - t;
}

bool ExtractParams(const std::string& str, std::multimap<std::string, std::string>& params, char sep)
{
	const char* p = str.c_str();
	
	while(*p) {
		std::string param = ReadStringItem(p, sep);
		
		std::string val;
		if(*p == '=') {
			p++;
			val = ReadStringItem(p, sep);
		}
		
		params.insert(std::pair<std::string, std::string>(param, val));
	}
	
	return true;
}

