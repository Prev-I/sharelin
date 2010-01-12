#include "types.hpp"
#include <cstdlib>

GUID::GUID() 
{
	for(int i = 0; i < 16; ++i)
		bytes[i] = 0;
}

GUID::GUID(const GUID& g)
{
	Assign(g);
}

GUID& GUID::operator=(const GUID& g)
{
	if(&g != this)
		Assign(g);
	return *this;
}

GUID::GUID(const byte* p)
{
	for(int i = 0; i < 16; ++i)
		bytes[i] = *(p + i);
}

void GUID::Generate()
{
	for(int i = 0; i < 16; ++i)
		bytes[i] = std::rand() % 0xFF;
}

void GUID::Assign(const GUID& g)
{
	for(int i = 0; i < 16; ++i)
		bytes[i] = g.bytes[i];
}

bool GUID::empty() const 
{
	return !(
			bytes[0] || bytes[1] || bytes[2] || bytes[3] ||
			bytes[4] || bytes[5] || bytes[6] || bytes[7] ||
			bytes[8] || bytes[9] || bytes[10] || bytes[11] ||
			bytes[12] || bytes[13] || bytes[14] || bytes[15]
		);
}	

GUID::operator bool() const
{
	return !empty();
}


