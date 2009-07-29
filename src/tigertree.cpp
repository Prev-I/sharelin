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

#include "tigertree.h"
#include <iostream>
#include <assert.h>
#include "tiger.h"
#include <unistd.h>
#include <fcntl.h>
#include "ttr.h"
#include <sys/stat.h>
#include "hashes.h"
#include "misc.h"

const uint BLOCK_SIZE = 1024; //1024;
const uint TIGER_SIZE = 24;
const int INVALID_NODE = 0;

void Tiger(const byte* buf, std::size_t len, byte* hash)
{
	::tiger((word64*)buf, len, (word64*)hash);
}

/*void TigerTree::Hasher::Init(uint64 fileSize, uint depth)
{
	offset = 0;
	tree_.Init(fileSize, depth);
}

void TigerTree::Hasher::Update(const byte* buf, size_t len)
{
	size_t i = 0;
	while(i < len)
	{
		const size_t n = std::min(len - i, TIGER_BLOCK_SIZE - offset_);
		memcpy(block_ + offset, buf + i, n);
		offset_ += n;
		i += n;
		if(offset == TIGER_BLOCK_SIZE)
		{
			OnBlock();
			offset = 0;
		}
	}
}
*/

void ShowHex(const byte* buf, int len, bool new_line)
{
	for(int i = 0; i < len; i++){
		printf("%02X ", buf[i]);
	} 
	
	if(new_line) std::cout << std::endl;
}

uint64 TigerTree::MinimalRange() const
{
	return minimal_range;
}

bool TigerTree::IsValidRange(int64 offset, int64 length, uint64* p_hash)
{
	int64 parent = (bottom + offset / minimal_range);
	int64 len = length / minimal_range + (length % minimal_range ? 1 : 0);
	while(len > 1) {
		parent /= 2;
		len = len % 2 ? len / 2 + 1 : len / 2;
	}
	assert(tree[parent]);
	
	return 0 == memcmp((byte*)p_hash, (byte*)tree[parent]->hash, 24);
}

void TigerTree::Init(uint64 sz, uint h)
{
	total_blocks = (sz % BLOCK_SIZE) ? sz / BLOCK_SIZE + 1 : sz / BLOCK_SIZE;
	
	height = 1;
	for(uint i = 1; i < total_blocks; i *= 2 ) height++; 
	
	minimal_range = BLOCK_SIZE;
	while(h && h < height) {
		height--;
		minimal_range *= 2;
		total_blocks = total_blocks % 2 ? (total_blocks + 1) / 2 : total_blocks / 2;
	}
	std::cout << "MINIMAL RANGE: " << minimal_range << std::endl;
	nodes = 0;
	for(uint i = 1, j = 1; i <= height; i++, j *= 2) nodes += j;
	
	bottom = nodes / 2;//nodes % 2 ? (nodes + 1) / 2 : nodes / 2;
	
	std::cout << "size: " << sz << " height: " << height << " nodes: " << nodes << " bottom:"<<bottom << " blocks: " << total_blocks << std::endl; 
	
//	return;
	//p_root = new TigerNode[nodes];
	tree.resize(nodes);
	
	for(uint i = 0; i < nodes; i++) tree[i] = 0;
	
	tree[0] = new TigerNode;
	
	for(uint i = 0; i < total_blocks; i++) {
		//std::cout << "C: " << bottom + i << std::endl;
		tree[bottom + i] = new TigerNode;
		int parent = (bottom + i - 1) / 2;
		while(parent && !tree[parent]) {
			tree[parent] = new TigerNode;
		//	std::cout << "P: " << parent << std::endl;
			parent = (parent - 1) / 2;
		}
//		int n = i + 1;
//		while(n == ((n >> 1) << 1)) {
//			n >> 1;
//		}
	}

}

/*void TigerTree::Get(byte*& pack, int& len)
{
	if(Empty()) throw tt_empty();
	
	int count = 0;
	for(unsigned int i = 0; i < tree.size(); i++) if(tree[i]) count++;
	len = count * TIGER_SIZE;
	pack = new byte[len];
	
	byte* p = pack;
	for(unsigned int i = 0; i < tree.size(); i++) {
		if(tree[i]) {
			memcpy(p, tree[i], TIGER_SIZE);
			p += TIGER_SIZE;
		}
	}
	
}*/

TigerTree::TigerTree() 
{
	total_blocks = 0;
	//current_blocks = 0;
}

TigerNode& TigerNode::operator=(const TigerNode& tn)
{
	if(this != &tn) 
		std::copy(tn.hash, tn.hash + TIGER_HASH_SIZE, hash);
	
	return *this;
}
TigerNode::TigerNode(const TigerNode& tn)
{
	std::copy(tn.hash, tn.hash + TIGER_HASH_SIZE, hash);
}

TigerTree& TigerTree::operator=(const TigerTree& tt)
{
	if(this != &tt) {
		total_blocks = tt.total_blocks;
		minimal_range = tt.minimal_range;
		nodes = tt.nodes;
		height = tt.height;
		bottom = tt.bottom;
		
		for(uint i = 0; i < tree.size(); i++) delete tree[i];
		
		tree.clear();
		
		for(uint i = 0; i < tt.tree.size(); i++){
			TigerNode* p = tt.tree[i];
			if(p)
				tree.push_back(new TigerNode(*p));
			else 
				tree.push_back(0);
		}
	}
	return *this;
}

TigerTree::TigerTree(const TigerTree& tt)
{
	total_blocks = tt.total_blocks;
	minimal_range = tt.minimal_range;
	nodes = tt.nodes;
	height = tt.height;
	bottom = tt.bottom;
	for(uint i = 0; i < tt.tree.size(); i++){
		TigerNode* p = tt.tree[i];
		if(p)
			tree.push_back(new TigerNode(*p));
		else 
			tree.push_back(0);
	}
}

TigerNode::TigerNode() 
{
	memset(hash, 0, 24);
}

void TigerTree::ToBytes(ByteVector& v)
{
	int count = 0;
	for(unsigned int i = 0; i < tree.size(); i++) 
		if(tree[i]) 
			count++;
	v.reserve(count * TIGER_SIZE);
	
	for(unsigned int i = 0; i < tree.size(); i++)
		if(tree[i]) 
			std::copy((byte*)tree[i]->hash, (byte*)tree[i]->hash + TIGER_SIZE, std::back_inserter(v));
}

TigerTree::~TigerTree()
{
	Clear();
}


bool TigerTree::Empty() const
{
	return tree.empty();
}

int TigerTree::Height() const
{
	return height;
}

bool TigerTree::FromBytes(const ByteVector& v, uint64 size)
{
	if(v.size() % TIGER_SIZE)
		return false;
	
	height = 1;
	nodes = 1;
	uint64 pwr = 1;
	while(nodes < v.size() / TIGER_SIZE) {
		height ++;
		pwr *= 2;
		nodes += pwr;
	}
	Init(size, height);
	
	uint offset = 0, nd = 0;
	while(offset + TIGER_SIZE <= v.size() && nd < nodes) {
		if(tree[nd]) {
			memcpy((byte*)tree[nd]->hash, &v[offset], TIGER_SIZE);
			offset += TIGER_SIZE;
		}
		++nd;
	}

	return Validate();	
}

bool TigerTree::Validate()
{
	if(tree.empty())
		return false;

	bool valid = true;
	for(std::size_t parent = 0; valid && parent < tree.size() / 2; ++parent)
	{
		if(tree[parent] == INVALID_NODE)
			continue;

		const std::size_t left = parent * 2 + 1;
		const std::size_t right = parent * 2 + 2;

		if(left >= tree.size() || tree[left] == INVALID_NODE)
			valid = false;
		else if(right >= tree.size() || tree[right] == INVALID_NODE)
			valid = memcmp(tree[parent]->hash, tree[left]->hash, TIGER_HASH_SIZE) == 0;
		else
		{
			assert(left < tree.size() && right < tree.size());
			assert(tree[left] && tree[right]);
			byte tmp[1 + 2 * TIGER_HASH_SIZE];
			tmp[0] = 0x01;
			std::copy(tree[left]->hash, tree[left]->hash + TIGER_HASH_SIZE, tmp + 1);
			std::copy(tree[right]->hash, tree[right]->hash + TIGER_HASH_SIZE, tmp + 1 + TIGER_HASH_SIZE);

			byte hash[TIGER_HASH_SIZE];
			Tiger(tmp, 1 + 2 * TIGER_HASH_SIZE, hash);
			valid = memcmp(tree[parent]->hash, hash, TIGER_HASH_SIZE) == 0;
		}
	}

	if(!valid)
		Clear();
	return valid;

}

void TigerTree::Clear()
{
	for(uint i = 0; i < tree.size(); i++) 
		if(tree[i]) 
			delete tree[i];
	
	tree.clear();
}

const byte* TigerTree::Root() const
{
	return (byte*)tree[0]->hash;
}

/*int main()
{
	TigerTree tt;
	int f = open("Alash.jpg", O_RDONLY);
	int sz = lseek(f, 0, SEEK_END);
	std::cout << "file size: " << sz << std::endl;
	lseek(f, 0, SEEK_SET);
	tt.Create(sz, 4);
	int n;
	byte buf[BLOCK_SIZE];
	int count = 0;
	//while(n = read(f, buf, BLOCK_SIZE)) {
	//	tt.AddBlock(buf, n, count);
//		count++;
//	}
	std::cout << "R: ";
//	PrintHex(tt.Root(), TIGER_SIZE, true);
//	uint64 x;
//	TigerTree tt;
//	do {
//		std::cin >> x;
//		tt.Create(x);
//		
//	}while(x);
	close(f);
	return 0;
}
*/
