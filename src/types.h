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

#ifndef TYPES_H
#define TYPES_H
#include <sys/types.h>
#include <assert.h>
#include <string>
#include <string.h>
#include <errno.h>
#include <vector>
typedef short int16;
typedef int int32;
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned int uint;
typedef long long int int64;
typedef unsigned long long int uint64;
typedef unsigned char byte;
typedef uint32 vendor_t;
typedef uint32 querykey_t;
typedef uint32 ID;
typedef uint32 IP;
typedef uint64 file_size_t;
typedef std::vector <byte> ByteVector;
typedef std::vector<std::string> StrVector;

const ID INVALID_ID = 0;

struct address4{
	address4(uint32 i = 0, uint16 p = 0):ip(i), port(p){}
	address4(char*, uint16);
	address4(const std::string& s);
	uint32 ip;
	uint16 port;
	bool Empty() const {return ip == 0;}
	operator bool() const { return !Empty(); }
};

struct GUID{
	byte bytes[16];
	
	GUID() { memset(bytes, 0, 16); }
	GUID(const byte* p);
	bool empty() const {
		for(int i = 0; i < 16; i++) 
			if( bytes[i] ) return false;
		return true;
	}
	operator bool() const 
	{ 
		return !empty();
	}
	
};

bool operator== (const GUID& g1, const GUID& g2);
bool operator< (const GUID& g1, const GUID& g2);
bool operator!= (const GUID& g1, const GUID& g2);
bool operator==(const address4& addr1, const address4& addr2);
bool operator!=(const address4& addr1, const address4& addr2);
bool operator<(const address4& addr1, const address4& addr2);

class NonCopyable {
private:
	NonCopyable(const NonCopyable&);
	NonCopyable& operator=(const NonCopyable&);
public:  
	NonCopyable(){};
};  

typedef byte NodeType;
const byte LEAF = 	1;
const byte HUB = 	1 << 1;

struct LibStatus {
	uint32 files;
	uint32 size; //kb
};
struct HubStatus {
	uint16 leaves;
	uint16 max_leaves;
};

struct NodeInfo{
	NodeInfo(): timestamp(0), vendor(0) {}
	uint32 timestamp;
	address4 address;
	GUID guid;
	LibStatus lib_status;
	HubStatus hub_status;
	uint32 vendor;
};

struct G2NodeInfo{
	NodeInfo node_info;
	bool g2mode;
	bool connecting;
	bool handshaking;
};

struct SearchInfo {
	bool hash;
	std::string keywords;
	int64 min;
	int64 max;
	int id;
	int results_count;
	bool active;
	int duration;
	uint32 time_start;
	uint32 time_stop;
};

class G2Packet;
class RequestSender{
public:
	virtual void Send(const G2Packet&) = 0;
	virtual address4 Address() = 0;
	virtual ~RequestSender() {}
};

#endif //TYPES_H
