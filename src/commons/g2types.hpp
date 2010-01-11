#ifndef G2TYPES_HPP
#define G2TYPES_HPP

#include "types.hpp"

struct HubInfo 
{
	HubInfo(): timestamp(0) {};
	uint32 timestamp;
	EndpointV4 endpoint;
};

#endif //G2TYPES_HPP
