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

#ifndef TIGERTREE_HPP
#define TIGERTREE_HPP

#include <vector>
#include "types.hpp"
#include <stdexcept>
	
namespace Hashes {

const size_t TIGER_BLOCK_SIZE = 1024;
const size_t TIGER_HASH_SIZE = 24;

//struct tt_empty{};


typedef std::vector<char> ByteVector; //temporary

class TigerTree 
{
public:
	typedef file_offset_t size_type;
	struct BadRange: public std::logic_error
	{
		BadRange(const char* s): std::logic_error(s) {}
	};

	struct Invalid: public std::runtime_error
	{
		Invalid(): std::runtime_error("Tree is invalid") {}
	};

	TigerTree();
	TigerTree(const TigerTree&);
	TigerTree& operator=(const TigerTree& tt);
	~TigerTree();

	size_type MinimalRange() const;
	void Init(size_type, uint);
	const char* Root() const;
	const char* Get(size_type offset, size_type length) const;
	void Clear();
	void FromBytes(const ByteVector& v, file_offset_t size);
	void ToBytes(ByteVector& v);
	bool IsValidRange(file_offset_t offset, file_offset_t length, const char* p_hash);
	bool Empty() const;
	void CopyFrom(const TigerTree& tt);

private:
	class Node
	{
	public:
		Node() {}
		Node(const Node& node);
		Node& operator=(const Node&);

		const char* begin() const { return bytes_; }
		char* begin() { return bytes_; }
		const char* end() const { return bytes_ + TIGER_HASH_SIZE; }
		char* end() { return bytes_ + TIGER_HASH_SIZE; }

	private:
		char bytes_[TIGER_HASH_SIZE];
	};

	bool Valid() const;

	std::vector <Node*> tree_;
	uint totalBlocks_;
	file_offset_t blockSize_;
};

} //namespace Hashes

#endif //TIGERTREE_HPP

