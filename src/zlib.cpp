/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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

#include "zlib.hpp"
#include <zlib.h>

void zlib::Compress(const zlib::ByteVector& src, zlib::ByteVector& dst)
{
	if(src.empty()) return;

	uLong srcSize = src.size();
	uLong dstSize = upperBound(srcSize);
	dst.resize(dstSize);

	if(Z_OK == compress(reinterpret_cast<Bytef*>(&dst[0]), &dstSize, reinterpret_cast<const Bytef*>(&src[0]), srcSize))
		dst.resize(dstSize);
	else
		throw zlib::error("Compress error");
}

void zlib::Uncompress(const zlib::ByteVector& src, zlib::ByteVector& dst, unsigned int maxSize)
{
	if(src.empty()) return;

	uLong srcSize = src.size();
	uLong dstSize = srcSize * 10;
	dst.resize(dstSize);
	int result;
	while(Z_BUF_ERROR == (result = uncompress(reinterpret_cast<Bytef*>(&dst[0]), &dstSize, reinterpret_cast<const Bytef*>(&src[0]), srcSize)))
	{
		dstSize <<= 1;
		if(maxSize && dstSize > maxSize)
			throw zlib::error("Maximum uncompressed size exceeded");
		dst.resize(dstSize);
	}

	switch(result)
	{
		case Z_OK: dst.resize(dstSize); break;
		case Z_MEM_ERROR: throw zlib::error("Z_MEM_ERROR");
		case Z_BUF_ERROR: throw zlib::error("Z_BUF_ERROR");
		case Z_DATA_ERROR: throw zlib::error("Z_DATA_ERROR");
	}
}

