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

#ifndef TIGERTREE_H
#define TIGERTREE_H

#include <vector>
#include <string>
#include "types.h"
	
const size_t TIGER_BLOCK_SIZE = 1024;
const size_t TIGER_HASH_SIZE = 24;
/*
class TigerTree
{
public:
	friend class Hasher;
	struct Node
	{
		unsigned char hash[TIGER_HASH_SIZE];
	};

	Init(uint64 size, uint height);
	const byte* Root() const;
	void Clear();
	bool FromBytes(const ByteVector& v, uint64 size);
	void ToBytes(ByteVector& v);
	bool ValidateRange(uint64 offset, uint64 length, const byte* pHash);
	bool Validate();
	bool Empty();

public:
	class Hasher
	{
		bool Init(uint64 fileSize, uint height);
		void Update(const byte* buf, size_t len);
		void Digest(TigerTree& tt);
	private:
		typedef std::stack<Node> NodeStack;
		NodeStack stack_;
		TigerTree tree_;
		byte buffer[TIGER_BLOCK_SIZE + 1];
		size_t offset;
	};

private:
	typedef std::vector<Node*> Nodes;
	Nodes nodes_;
};

*/	


struct tt_empty{};

class TigerNode {
public:
	byte hash[TIGER_HASH_SIZE];
	TigerNode();
	TigerNode& operator=(const TigerNode& tn);
	TigerNode(const TigerNode& tn);
};


class TigerTree {
public:
	TigerTree& operator=(const TigerTree& tt);
	uint64 MinimalRange() const;
	void Init(uint64 sz, uint h);
	TigerTree();
	TigerTree(const TigerTree& tt);
	const byte* Root() const;
	bool Validate();
	void Clear();
	bool FromBytes(const ByteVector& v, uint64 size);
	void ToBytes(ByteVector& v);
	bool IsValidRange(int64 offset, int64 length, uint64* p_hash);
	int Height() const;
	bool Empty() const;
	~TigerTree();

private:
	std::vector <TigerNode*> tree;
	uint height, nodes;
	uint total_blocks;
	uint64 minimal_range;
	uint bottom;

};

#endif //TIGERTREE_H

