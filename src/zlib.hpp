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

#ifndef ZLIB_HPP
#define ZLIB_HPP

#include <stdexcept>
#include <vector>

namespace zlib
{
	typedef std::vector <char> ByteVector;
	class error: public std::runtime_error
	{
	public:
		explicit error(const std::string& err): std::runtime_error(err) {}
	};

	void Compress(const ByteVector& src, ByteVector& dst) throw;
	void Uncompress(const ByteVector& src, ByteVector& dst, unsigned int maxSize = 0) throw;

	template <typename SrcIterator, typename DstIterator>
	void Compress(SrcIterator begin, SrcIterator end, DstIterator dest)
	{
		ByteVector srcv(begin, end);
		ByteVector dstv;
		Compress(srcv, dstv);
		std::copy(dstv.begin(), dstv.end(), dest);
	}

	template <typename SrcIterator, typename DstIterator>
	void Uncompress(SrcIterator begin, SrcIterator end, DstIterator dest)
	{
		ByteVector srcv(begin, end);
		ByteVector dstv;
		Uncompress(srcv, dstv);
		std::copy(dstv.begin(), dstv.end(), dest);
	}
}

#endif //ZLIB_HPP

