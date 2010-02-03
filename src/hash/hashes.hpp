/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef HASHES_HPP
#define HASHES_HPP

#include "hash.hpp"
#include <bincode/bincode.hpp>

namespace Hashes {
/*
class BPEncoder
{
public:
	template <typename InputIterator, typename OutputIterator>
	void Encode(InputIterator begin, InputIterator end, OutputIterator out)
	{
		char bufferIn[44];

		int offset = 0;
		InputIterator i = begin;
		for(; i < 44 && i != end; ++i, ++offset)
			bufferIn[offset] = *i;

		assert(i == end);
		assert(offset == 44);

		std::string bufferOut;
		Conv::Convert<Conv::Base32::CompactEncoder>(bufferIn, bufferIn + 20, std::back_inserter(bufferOut));
		bufferOut.push_back('.');
		Conv::Convert<Conv::Base32::CompactEncoder>(bufferIn + 20, bufferIn + 44, std::back_inserter(bufferOut));

		std::copy(bufferOut.begin(), bufferOut.end(), out);
	}	

private:
	enum {BUFFER_SIZE = 44};
	char buffer_[BUFFER_SIZE];
	int size_;
};

class BPDecoder
{
public:
	template <typename IteratorOut>
	void Process(char c, IteratorOut out)
	{
		buffer_.push_back(c);
	}

	template <typename IteratorOut>
	void Finish(IteratorOut out)
	{
		using namespace BinCoder;
		
		const std::size_t pos = buffer_.find('.');

		if(pos == std::string::npos)
			throw BinCode::Error("Hash size");

		std::vector<char> sha1;
		std::vector<char> ttr;

		Convert<Base32::Decoder>(buffer_.begin(), buffer_.begin() + pos, std::back_inserter(sha1));
		Convert<Base32::Decoder>(buffer_.begin() + pos + 1, buffer_.end(), std::back_inserter(ttr));

		if(sha1.size() != 20 || ttr.size() != 24)
			throw BinCode::Error("Hash size");

		std::copy(sha1.begin(), sha1.end(), out);
		for(int i = 0; i < 20; ++i, ++out);
		std::copy(ttr.begin(), ttr.end(), out);
	}


private:
	std::string buffer_;
}
*/

const std::size_t SHA1_SIZE = 20;
const std::size_t TTR_SIZE = 24;
const std::size_t MD5_SIZE = 16;
const std::size_t BP_SIZE = SHA1_SIZE + TTR_SIZE;

struct type_sha1{};
struct type_md5{};
struct type_ttr{};
struct type_bp{};
struct type_ed2k{};

typedef Hash<type_md5, 16, BinCode::Hex::Ecoder, BinCode::Hex::Decoder> MD5;
typedef Hash<type_ed2k, 16, BinCode::Hex::Encoder, BinCode::Hex::Decoder> ED2K;
typedef Hash<type_sha1, 20, BinCode::Base32::Encoder, BinCode::Base32::Decoder> SHA1;
typedef Hash<type_ttr, 24, BinCode::Base32::Encoder, BinCode::Base32::Decoder> TTR;
typedef Hash<type_bp, 44, BinCode::Base32::Encoder, BinCode::Base32::Decoder> BP;


BP ComposeBP(const SHA1& sha1, const TTR& ttr);
void DecomposeBP(const BP& bp, SHA1& sha1, TTR& ttr);

} //namespace Hashes

#endif //HASHES_HPP
