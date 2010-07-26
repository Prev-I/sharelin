#ifndef SHAREDFILE_H
#define SHAREDFILE_H

#include "types.h"
#include "vectorspec.h"
#include <string>
#include "hashes.h"

struct SharedFile
{
	SharedFile(): size(0), hashed(0), hits(0), requests(0), id(0), partial(INVALID_ID) {}
	
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::ED2K ed2k;
	Hashes::TTR ttr;
	Hashes::BP bp;
	uint64 size;
	std::string name;
	time_t hashed;
	uint hits;
	uint requests;
	ByteVector raw_tiger;
	ID id;
	ID partial;
};

#endif //SHAREDFILE_H
