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
#include <stdexcept>
#include <iterator>
	
#include "types.hpp"

class TigerTree 
{
public:
	enum { HASH_SIZE = 24 };
	enum { BLOCK_SIZE = 1024 };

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

	size_type minimalRange() const;
	void init(size_type, uint);
	const char* root() const;
	const char* get(size_type offset, size_type length) const;
	void clear();

	bool isValidRange(file_offset_t offset, file_offset_t length, const char* p_hash);
	bool empty() const;
	void copyFrom(const TigerTree& tt);
	std::size_t sizeInBytes() const;

	template <typename T>
	void toBytes(T out) const
	{
		for(size_t i = 0; i < tree_.size(); i++)
			if(tree_[i]) std::copy(tree_[i]->begin(), tree_[i]->end(), out);
	}

	template <typename T>
	void fromBytes(T begin, uint nbytes, size_type size)
	{
		if(nbytes % HASH_SIZE) throw Invalid();
	
		uint height = 1;
		uint nodes = 1;
		file_offset_t pwr = 1;
		while(nodes < nbytes / HASH_SIZE) 
		{
			height ++;
			pwr *= 2;
			nodes += pwr;
		}
		init(size, height);
	
		uint offset = 0, nd = 0;
		while(offset + HASH_SIZE <= nbytes && nd < nodes) 
		{
			if(tree_[nd]) 
			{
				T next = begin;
				std::advance(next, int(HASH_SIZE));
				std::copy(begin, next, tree_[nd]->begin());
				begin = next;	
				offset += HASH_SIZE;
			}
			++nd;
		}

		if(!valid())
		{
			clear();
			throw Invalid();
		}
	}


private:
	class Node
	{
	public:
		Node() {}
		Node(const Node& node);
		Node& operator=(const Node&);

		const char* begin() const { return bytes_; }
		char* begin() { return bytes_; }
		const char* end() const { return bytes_ + HASH_SIZE; }
		char* end() { return bytes_ + HASH_SIZE; }

	private:
		char bytes_[HASH_SIZE];
	};

	bool valid() const;

	std::vector <Node*> tree_;
	uint totalBlocks_;
	file_offset_t blockSize_;
};

#endif //TIGERTREE_HPP

