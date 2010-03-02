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

class BPConverter
{
public:
	template <typename InputIterator, typename OutpoutIterator>
	static void Encode(InputIterator begin, InputIterator end, OutputIterator out)
	{
		InputIterator sep;
		for(std::size_t i = 0; sep != end && i < SHA1_SIZE; ++i, ++sep);
		assert(sep != end);

		Conv::Base32::Encode(begin, sep, out);
		for(std::size_t i = 0; i < SHA1_SIZE; ++i, ++out);
		*out++ = '.';

		Conv::Base32::Encode(sep, end, out);

#ifdef DEBUG
		for(std::size_t i = 0; i < BP_SIZE; ++i, ++begin)
			assert(begin != end);
#endif
	}

	template <typename InputIterator, typename OutpoutIterator>
	static void Decode(InputIterator begin, InputIterator end, OutputIterator out)
	{
		InputIterator sep = begin;
		while(sep != end && *sep != '.') ++sep;
		if(sep == end || sep == begin) throw Error("BP separator error.");
		assert(*sep == '.');

		std::vector<char> sha1;
		std::vector<char> ttr;
		Conv::Base32::Decode(begin, sep, std::back_inserter(sha1));
		++sep;
		Conv::Base32::Decode(sep, end, std::back_inserter(ttr));

		for(std::size_t i = 0; i < sha1.size(); ++i)
			*out++ = sha1[i];
		for(std::size_t i = 0; i < ttr.size(); ++i)
			*out++ = ttr[i];
	}
};
/*
template <class Converter>
class HashCoder
{
public:
	template <typename InputIterator>
	static std::string ToString(InputIterator begin, InputIterator end)
	{
		std::string result;
		Converter::Encode(begin, end, std::back_inserter(result));
		return result;
	}

	template <typename InputIterator>
	static void FromString(const std::string& s, InputIterator begin, InputIterator end)
	{
		std::vector<char> v;
		Converter::Decode(s.begin(), s.end(), std::back_inserter(v));
		for(std::size_t i = 0; i < v.size(); ++i)
		{
			if(begin == end) 
				throw Error("FromString: source too big");
			assert(begin != end);
			*begin++ = v[i];
		}

		if(begin != end) 
			throw Error("FromString: source too small");
	}
};
*/

class Base32HashConverter
{
public:
	template <typename InputIterator, typename OutpoutIterator>
	static void Encode(InputIterator ibegin, InputIterator iend, OutputIterator iout)
	{
		Conv::Base32::Encode(ibegin, iend, iout, Conv::Base32::compact);
	}

	template <typename InputIterator, typename OutpoutIterator>
	static void Decode(InputIterator ibegin, InputIterator iend, OutputIterator iout)
	{
		Conv::Base32::Decode(ibegin, iend, iout);
	}
};
	
struct type_sha1{};
struct type_md5{};
struct type_ttr{};
struct type_bp{};
struct type_ed2k{};

typedef Hash<type_md5, MD5_SIZE, Conv::Hex> MD5;
typedef Hash<type_ed2k, ED2K_SIZE, Conv::Hex> ED2K;
typedef Hash<type_sha1, SHA1_SIZE, Base32HashConverter> SHA1;
typedef Hash<type_ttr, TTR_SIZE, Base32HashConverter> TTR;

class BP: public Hash<type_bp, BP_SIZE, BPConverter>
{
public:
	BP() {} 
	BP(const BP& bp)
	{
		Assign(bp.begin);
	}

	BP(const SHA1& sha1, const TTR& ttr)
	{
		std::copy(sha1.begin(), sha1.end(), hash_);
		std::copy(ttr.begin(), ttr.end(), hash_ + SHA1_SIZE);
	}

	void Split(SHA1& sha1, TTR& ttr) const
	{
		sha1.Assign(hash_);
		ttr.Assign(hash_ + SHA1_SIZE);
	}

	SHA1 GetSHA1() const 
	{
		SHA1 h(hash_);
		return h;
	}

	TTR GetTTR() const
	{
		TTR h(hash_ + SHA1_SIZE);
		return h;
	}

	using Hash<type_bp, BP_SIZE, BPConverter>::operator= (const Hash<type_bp, BP_SIZE, BPConverter>&);
};

} //namespace Hashes

#endif //HASHES_HPP
