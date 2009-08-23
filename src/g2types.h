#ifndef G2TYPES_H
#define G2TYPES_H

#include "types.h"
#include <string>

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
	GUID();
	GUID(const byte* p);
	bool empty() const; 

	byte bytes[16];
};

bool operator== (const GUID& g1, const GUID& g2);
bool operator< (const GUID& g1, const GUID& g2);
bool operator!= (const GUID& g1, const GUID& g2);
bool operator==(const address4& addr1, const address4& addr2);
bool operator!=(const address4& addr1, const address4& addr2);
bool operator<(const address4& addr1, const address4& addr2);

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

#endif //G2TYPES_H
