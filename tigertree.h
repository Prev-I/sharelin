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
	//byte leaf[25];
	//byte node[25];
	int bottom;
	void HashNode (uint64* tt, int pos);
	void UpdateNode(int pos);
	bool VerifyNode(int pos);
	void Invalidate(int pos);
//TigerNode* p_root;

	
	
public:
	TigerTree& operator=(const TigerTree& tt);
//	enum {VALID, INVALID, UNKNOWN};
	void AddBlock(const byte* buf, int len, int pos);
	void Create(uint64 sz, int h);
	TigerTree();
	TigerTree(const TigerTree& tt);
	const byte* Root() const;
	//byte ValidateRange(const byte*uint64 offset, uint64 length);
	void SetRoot(const byte* hash);
	void Set(const byte* p_buf, int len);
	bool Validate();
	void Clear();
	bool Save(const std::string& fname);
	bool Load(const std::string& fname, int64 file_size);
	int64 MinimalRange() const;
	bool IsValidRange(const char* fname, int64 offset, int64 length);
	bool IsValidRange(int64 offset, int64 length, uint64* p_hash);
	int Height() const;
	bool Empty() const;
	~TigerTree();
};

/*	
void BuildNextLayer(TigerNode* p_next_layer, TigerNode* p_current_layer, int current_layer_size) 
{
	int i;
	
	for(i = 0; i < current_layer_size; i +=2 ) {
		TreeNode* p_parent = new TreeNode;
		p_parent->p_left = p_current_layer[i];
		if(i < current_layer_size - 1)
			p_parent->p_right = p_current_layer[i+1];
		else 
			p_parent->p_right = 0;
		
		p_next_layer[i / 2] = p_parent;
		
	}
	
}
*/
#endif //TIGERTREE_H

