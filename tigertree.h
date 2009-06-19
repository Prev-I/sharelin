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

typedef unsigned long long int uint64;
typedef long long int int64;
typedef unsigned char byte;
	
struct tt_empty{};

class TigerNode {
public:
	uint64 hash[3];
	bool valid;
	TigerNode();
	TigerNode& operator=(const TigerNode& tn);
	TigerNode(const TigerNode& tn);
};


class TigerTree {
	std::vector <TigerNode*> tree;
	int height, nodes;
	int total_blocks;
	int minimal_range;
	int bottom;
	void HashNode (uint64* tt, int pos);
	void UpdateNode(int pos);
	bool VerifyNode(int pos);
	void Invalidate(int pos);

	
	
public:
	TigerTree& operator=(const TigerTree& tt);
	void AddBlock(const byte* buf, int len, int pos);
	void Create(uint64 sz, int h);
	TigerTree();
	TigerTree(const TigerTree& tt);
	const byte* Root() const;
	void SetRoot(const byte* hash);
	void Set(const byte* p_buf, int len);
	void Get(byte*& pack, int& len);
	bool Validate();
	void Clear();
	bool Save(const std::string& fname);
	bool Load(const std::string& fname, int64 file_size);
	int64 MinimalRange() const;
	bool IsValidRange(int64 offset, int64 length, uint64* p_hash);
	int Height() const;
	bool Empty() const;
	~TigerTree();
};

#endif //TIGERTREE_H

