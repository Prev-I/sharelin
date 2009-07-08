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
#include "misc.h"
#include <zlib.h>
#include <fstream>
#include <sstream>
#include <arpa/inet.h>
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
#include <iostream>
#include "verbose.h"
#include "settings.h"
#include "sha1.h"
#include "ttr.h"
#include "ed2khash.h"
#include "md5.h"

extern Settings settings;

int Progress(int n, int total)
{
	return total == 0 ? 0 : 100 * n / total;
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
}

bool IsInt(std::string s)
{
	int x;
	return sscanf(s.c_str(), "%d", &x) == 1;
}

std::string ToLower(std::string s){ //TODO utf8
	std::transform(s.begin(), s.end(), s.begin(), ::tolower);
	return s;
}

bool IsUInt(std::string s)
{
	unsigned int x;
	return sscanf(s.c_str(), "%u", &x) == 1;
	
}

bool IsUFloat(std::string s)
{
	double d;
	return sscanf(s.c_str(), "%lf", &d) == 1 && d >= 0;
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
	for(int i = 0; i < size; i++, p++)	{
		byte b1 = HexToByte(hex[2*i]);
		byte b2 = HexToByte(hex[2*i + 1]);
		if(b1 == 0xff || b2 == 0xff)
			return 0;
		*p = (b1 << 4) | b2; //TODO error check
	}
	return size;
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

void ExtractUrn(const G2Packet& urn, Hashes::SHA1& sha1, Hashes::TTR& ttr, Hashes::MD5& md5, Hashes::ED2K& ed2k, Hashes::BP& bp)
{
	if(urn.PayloadSize() < 16) G2Packet::BadPacket();
							
	if(memcmp(urn.PayloadData(), "sha1\0", 5) == 0 && urn.PayloadSize() == 5 + Hashes::SHA1::Size())
		sha1 = Hashes::SHA1(urn.PayloadData() + 5);
	if(memcmp(urn.PayloadData(), "ttr\0", 4) == 0 && urn.PayloadSize() == 4 + Hashes::TTR::Size())
		ttr = Hashes::TTR(urn.PayloadData() + 4);
	if(memcmp(urn.PayloadData(), "tree:tiger/\0", 12) == 0 && urn.PayloadSize() == 12 + Hashes::TTR::Size())
		ttr = Hashes::TTR(urn.PayloadData() + 12);
	if(memcmp(urn.PayloadData(), "bp\0", 3) == 0 && urn.PayloadSize() == 3 + Hashes::BP::Size())
		bp = Hashes::BP(urn.PayloadData() + 3);
	if(memcmp(urn.PayloadData(), "md5\0", 4) == 0 && urn.PayloadSize() == 4 + Hashes::MD5::Size())
		md5 = Hashes::MD5(urn.PayloadData() + 4);
	if(memcmp(urn.PayloadData(), "ed2k\0", 5) == 0 && urn.PayloadSize() == 5 + Hashes::ED2K::Size())
		ed2k = Hashes::ED2K(urn.PayloadData() + 5);
	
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

bool HashFile(const char* fname, int64* p_size, Hashes::SHA1* p_sha1, Hashes::MD5* p_md5, Hashes::TTR* p_ttr, Hashes::BP* p_bp, Hashes::ED2K* p_ed2k, uint rate) 
{
	const int buf_size = 1024;
	//uint delay = 0;
	//if(rate) delay = 1000000 / ( rate ); //rate in KB, buf_size = 1KB
	//std::cout << "delay: " << delay << std::endl;
	char buf[buf_size];
	int n;
	if(p_size) *p_size = 0;
	
	SHA1Context 	ctx_sha1;
	md5_state_t 	ctx_md5;
	TT_CONTEXT 	ctx_ttr;
	ed2k_ctx_t	ctx_ed2k;
	
	SHA1Reset	( &ctx_sha1 );
	md5_init	( &ctx_md5 );
	tt_init	( &ctx_ttr );
	ed2k_init ( &ctx_ed2k );
	
	
	int f = open(fname, O_RDONLY);
	if(f < 0) return false;
	
	uint current_rate = 0;
	time_t current_time = time(0);
	while((n = read(f, buf, buf_size)) > 0){
		if(rate) {
			current_rate++;
			while(current_rate >= rate && current_time == time(0)) usleep(1);
			if(current_time != time(0)) {
				current_time = time(0);
				current_rate = 0;
			}
		//	usleep(delay);
		}
		if(p_size){ *p_size += n;
//			std::cout << *p_size / 1024 << std::endl;
		}
		if(p_sha1) SHA1Input	(&ctx_sha1, (uint8_t*)buf, n);	
		if(p_md5)  md5_append	(&ctx_md5, (md5_byte_t*)buf, n);	
		if(p_ttr)  tt_update	(&ctx_ttr, (byte*)buf, n);	
		if(p_ed2k) ed2k_update	(&ctx_ed2k, (unsigned char*)buf, n);
	}
	close(f);
	if(n < 0) return false;
	
	SHA1Result(&ctx_sha1, (uint8_t*)buf);
	if(p_sha1) p_sha1->Set((byte*)buf);
	
	md5_finish(&ctx_md5, (md5_byte_t*)buf);
	if(p_md5) p_md5->Set((byte*)buf);
	
	tt_digest(&ctx_ttr, (byte*)buf);
	if(p_ttr) p_ttr->Set((byte*)buf);
	
	if(p_sha1 && p_ttr && p_bp)
		*p_bp = ComposeBP(*p_sha1, *p_ttr);
	
	ed2k_finish(&ctx_ed2k, (byte*)buf);
	if(p_ed2k) p_ed2k->Set((byte*)buf);
	
	return true;
}

std::string RelativeName(const std::string& filename)
{
	std::string::size_type pos = filename.find_last_of( '/' );
	return pos == std::string::npos ? filename : filename.substr( pos + 1 );
}

/**
    Parses URL into URL struct. 
    Accepts only http:// URLs. Does not support usernames & passwords.
    sURL: An URL to parse
    pURL: URL struct to fill
    
    Returns true if URL was successfully parsed, false otherwise.
*/

bool ParseURL(std::string sURL, URL* pURL)
{
	if( sURL.compare(0, 7, "http://") != 0 ) // we accept only http (no support for https yet)
	    return false;
	
	pURL->sProto = "http";
	
	std::string sHost;
	int pos = sURL.find("/", 8);
	if( pos == -1 )		// hmm, maybe URL like this http://host.com (without trailing slash), we reject them
	    return false;
	    
	sHost = sURL.substr(7, pos - 7);
	
	int ppos = sHost.find(":", 0);
	int port = 80; // for http
	
	if( ppos > 0 )
	{
	    port = atoi(sHost.substr(ppos + 1).c_str());
	    sHost = sHost.substr(0, ppos);
	}
	
	pURL->sHost = sHost;
	pURL->nPort = port;
	
	std::string sURI = sURL.substr(pos);
	pURL->sURI = sURI;
	
	int qpos = sURI.find("?", 0);
	pURL->sQuery = "";
	
	if( qpos > 0 )
	{
	    pURL->sQuery = sURI.substr(qpos + 1);
	    pURL->sURI = sURI.substr(0, qpos);
	}
	
	return true;
}

int UrlEncode(const char *source, char *dest, unsigned max)  
{
  static const char *digits = "0123456789ABCDEF";
  unsigned char ch;
  unsigned len = 0;
  char *start = dest;

  while (len < max - 4 && *source)
  {
    ch = (unsigned char)*source;
    if (*source == ' ') {
      *dest++ = '+';
    }
    else if (isalnum(ch) || strchr("-_.!~*'()", ch)) {
      *dest++ = *source;
    }
    else {
      *dest++ = '%';
      *dest++ = digits[(ch >> 4) & 0x0F];
      *dest++ = digits[       ch & 0x0F];
    }  
    source++;
  }
  *dest = 0;
  return start - dest;
}

std::string UrlEncodeString(const std::string & decoded) 
{
  const char * sz_decoded = decoded.c_str();
  size_t needed_length = decoded.length() * 3 + 3;
  char stackalloc[64];
  char * buf = needed_length > sizeof(stackalloc)/sizeof(*stackalloc) ?
    (char *)malloc(needed_length) : stackalloc;
  UrlEncode(decoded.c_str(), buf, needed_length);
  std::string result(buf);
  if (buf != stackalloc) {
    free(buf);
  }
  return result;
}
