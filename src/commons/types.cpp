#include "types.hpp"

bool operator<(const EndpointV4& p1, const EndpointV4& p2)
{     
      return p1.ip < p2.ip || (p1.ip == p2.ip && p1.port < p2.port);
}

bool operator==(const EndpointV4& p1, const EndpointV4& p2)
{
	return p1.ip == p1.ip && p1.port == p2.port;
}

bool operator!=(const EndpointV4& p1, const EndpointV4& p2)
{
	return !(p1 == p2);
}

