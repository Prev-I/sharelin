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
#include "hash.h"
#include "misc.h"

const int BLOCK_SIZE = 1024; //1024;
const int TIGER_SIZE = 24;

void ShowHex(const byte* buf, int len, bool new_line)
{
	for(int i = 0; i < len; i++){
		printf("%02X ", buf[i]);
	} 
	
	if(new_line) std::cout << std::endl;
}

int64 TigerTree::MinimalRange() const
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

bool TigerTree::IsValidRange(const char* fname, int64 offset, int64 length)
{
	int f = open(fname, O_RDONLY);
	assert(f >= 0);
	
	assert(lseek(f, offset, SEEK_SET) >= 0);
	
	TT_CONTEXT ctx;
	tt_init(&ctx);
	char buf[1024];
	for(int64 i = offset; i < offset + length; i += 1024) {
		int n = read(f, buf, 1024);
		assert(n > 0);
		tt_update(&ctx, (byte*)buf, n);
	}
	close(f);
	uint64 ttr[3];
	tt_digest(&ctx, (byte*)ttr);
	//printf("F:"); ShowHex((byte*)ttr, 24, true);
	int64 parent = (bottom + offset / minimal_range);
	assert(tree[parent]);
	return 0 == memcmp((byte*)ttr, (byte*)tree[parent]->hash, 24);
	//printf("C:"); ShowHex((byte*)tree[parent]->hash, 24, true);
	
	//return true;
	
}

void TigerTree::Create(uint64 sz, int h)
{
	total_blocks = (sz % BLOCK_SIZE) ? sz / BLOCK_SIZE + 1 : sz / BLOCK_SIZE;
	
	height = 1;
	for(int i = 1; i < total_blocks; i *= 2 ) height++; 
	
	minimal_range = BLOCK_SIZE;
	while(h && h < height) {
		height--;
		minimal_range *= 2;
		total_blocks = total_blocks % 2 ? (total_blocks + 1) / 2 : total_blocks / 2;
	}
	std::cout << "MINIMAL RANGE: " << minimal_range << std::endl;
	nodes = 0;
	for(int i = 1, j = 1; i <= height; i++, j *= 2) nodes += j;
	
	bottom = nodes / 2;//nodes % 2 ? (nodes + 1) / 2 : nodes / 2;
	
	std::cout << "size: " << sz << " height: " << height << " nodes: " << nodes << " bottom:"<<bottom << " blocks: " << total_blocks << std::endl; 
	
//	return;
	//p_root = new TigerNode[nodes];
	tree.resize(nodes);
	
	for(int i = 0; i < nodes; i++) tree[i] = 0;
	
	tree[0] = new TigerNode;
	
	for(int i = 0; i < total_blocks; i++) {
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

TigerTree::TigerTree() 
{
	total_blocks = 0;
	//current_blocks = 0;
}

TigerNode& TigerNode::operator=(const TigerNode& tn)
{
	if(this != &tn) {
		hash[0] = tn.hash[0];
		hash[1] = tn.hash[1];
		hash[2] = tn.hash[2];
		valid = tn.valid;
	}
	
	return *this;
}
TigerNode::TigerNode(const TigerNode& tn)
{
	hash[0] = tn.hash[0];
	hash[1] = tn.hash[1];
	hash[2] = tn.hash[2];
	valid = tn.valid;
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
	valid = false;
	memset(hash, 0, 24);
}

void TigerTree::AddBlock(const byte* buf, int len, int pos) {
	assert(len <= BLOCK_SIZE);
	assert(len > 0);
	assert(pos < total_blocks);
	
	byte leaf[1 + BLOCK_SIZE];
	leaf[0] = 0;
	
	memcpy(leaf + 1, buf, len);
	tiger((word64*)leaf, len + 1, tree[bottom + pos]->hash);
	tree[bottom + pos]->valid = true;
//	std::cout << "C: ";
//	PrintHex((byte*)tree[bottom + pos]->hash, 24, true);
	UpdateNode((bottom+pos - 1)/2);
//	HashUpdated(bottom + number);
}

void TigerTree::HashNode (uint64* tt, int pos)
{
	if(tree[2*pos+1] && tree[2*pos+2]) {
		byte buf[1 + 2 * TIGER_SIZE];
		buf[0] = 1;
//		std::cout << "C: ";
//		PrintHex((byte*)tree[2*pos+1]->hash, 24, true);
//		std::cout << "S: ";
//		PrintHex((byte*)tree[2*pos+2]->hash, 24, true);
		memcpy(buf + 1, tree[2*pos+1]->hash, TIGER_SIZE);
		memcpy(buf + 1 + TIGER_SIZE, tree[2*pos+2]->hash, TIGER_SIZE);
		tiger((word64*)buf, 1+ 2 * TIGER_SIZE, tt);
	//	std::cout << "N: ";
	//	PrintHex((byte*)tt, 24, true);
	}
	else {
		assert(tree[2*pos+1]);
		memcpy(tt, tree[2*pos+1]->hash, TIGER_SIZE);
	}
}

void TigerTree::SetRoot(const byte* hash) {
	memcpy(tree[0]->hash, hash, TIGER_SIZE);
	tree[0]->valid = true;
}

bool TigerTree::VerifyNode(int pos)
{
	assert(pos < nodes);
	assert(tree[pos]);
	uint64 hash[3];
	HashNode(hash, pos);
	//PrintHex((byte*)hash, 24);
	//PrintHex((byte*)tree[pos]->hash, 24);
	//std::cout << std::endl;
	return 0 == memcmp((byte*)hash, (byte*)tree[pos]->hash, TIGER_SIZE);
}

/*bool TigerTree::ValidateNode(int pos)
{
	if(VerifyNode(pos)) {
		tree[2*pos+1]->valid = true;
		if(tree[2*pos+2])
			tree[2*pos+2]->valid = true;
		return true;
	}
	return false;
}
*/
//void ValidateBlock(const char* buf, int len, int pos) {
//}

/*bool TigerTree::ValidateUp(int pos) 
{
	if(tree[pos]->valid) 
		return ValidateNode(pos);
	
	HashNode(tree[pos]->hash, pos);
	
	return ValidateUp((pos - 1) / 2);
}
*/
TigerTree::~TigerTree()
{
	Clear();
}

bool TigerTree::Save(const std::string& fname)
{
	int f = open(fname.c_str(), O_CREAT|O_WRONLY);
	if(f < 0) return false;
	fchmod(f, S_IRUSR | S_IWUSR);
	
	for(uint i = 0; i < tree.size(); i++) {
		if(!tree[i]) continue;
		
		write(f, (byte*)tree[i]->hash, TIGER_SIZE);
	}
	close(f);
	return true;
}

bool TigerTree::Empty() const
{
	return tree.empty();
}

int TigerTree::Height() const
{
	return height;
}

bool TigerTree::Load(const std::string& fname, int64 file_size)
{
	int f = open(fname.c_str(), O_RDONLY);
	if(f < 0) return false;
	
	int sz = lseek(f, 0, SEEK_END);
	if(sz < TIGER_SIZE) return 0;
	lseek(f, 0, SEEK_SET);
	
	byte* buf = new byte[sz];
	int i = 0;
	int n;
	while( (n = read(f, buf + i, 1024)) > 0) i += n;
	if(i != sz) return false;
	
	height = 1;
	nodes = 1;
	int64 pwr = 1;
	while(nodes < sz / 24) {
		height ++;
		pwr *= 2;
		nodes += pwr;
	}
	Create(file_size, height);
	Set(buf, sz);
	return Validate();
	
}

bool TigerTree::Validate()
{
	assert(!tree.empty());
	
	tree[0]->valid = true;
	//invalidate all
	for(int i = 1; i < nodes; i++) 
		if(tree[i]) tree[i]->valid = false;
	
	for(int i = 0; i < nodes / 2 - 1; i++) {
		if(!tree[i]) continue;
		
		if(!VerifyNode(i)) {
			std::cout << "FAIL\n" << std::endl; 
			return false;
		}
		
		tree[i]->valid = true;
/*		if(!tree[i] || !tree[i]->valid) continue;
		
		if(VerifyNode(i)) {
			tree[2*i+1]->valid = true;
			if(tree[2*i+2])
				tree[2*i+2]->valid = true;
		}
		else 
			return false;
		
		*/
	}
	return true;
}

void TigerTree::Invalidate(int pos) 
{
	tree[pos]->valid = false;
	
	if(2 * pos + 2 < nodes) {
		Invalidate(2 * pos + 1);
		if(tree[2 * pos + 2])
			Invalidate(2 * pos + 2);
	}
}

void TigerTree::Clear()
{
	for(uint i = 0; i < tree.size(); i++) 
		if(tree[i]) 
			delete tree[i];
	
	tree.clear();
}

void TigerTree::Set(const byte* p_buf, int len)
{
	assert(len / TIGER_SIZE <= nodes);
	int i = 0, j = 0;
	while(i < len && j < nodes) {
		if(tree[j]) {
			memcpy((byte*)tree[j]->hash, p_buf + i, TIGER_SIZE);
			//ShowHex((byte*)tree[j]->hash, 24, true);
			tree[j]->valid = true;
			i += TIGER_SIZE;
		}
		j++;
	}
/*	int j = 0;
	for(int i = 0; i < len; i += TIGER_SIZE) {
		
	}*/
}

void TigerTree::UpdateNode(int pos)
{
	if(!tree[2*pos+1]->valid) return;
	
	if(tree[2*pos+2] && !tree[2*pos+2]->valid)
		return;
	
	if(tree[pos]->valid) {
		if(!VerifyNode(pos)) {
			Invalidate(pos);
			tree[pos]->valid = true;
		}
	}
	else {
//		uint64 tt[3];	
		HashNode(tree[pos]->hash, pos);
		tree[pos]->valid = true;
	
		if(pos > 0)
			UpdateNode((pos - 1)/ 2);
	}

/*	if(pos == 0) {
		uint64 tt[3];
		HashNode(tt, pos);
		memcpy(tree[pos]->hash, tt, TIGER_SIZE);
		tree[pos]->valid = true;
	}
	
	if(tree[pos]->valid) {
		uint64 tt[3];
		HashNode(tt, pos);
		if(memcmp(tree[pos]->hash, tt, TIGER_SIZE) == 0) {
			tree[2*pos+1]->valid = true;
			if(tree[2*pos+2]) tree[2*pos+2]->valid = true;
		}
		return;
	}
	
	if(!tree[pos]->valid) {
		uint64 tt[3];
		HashNode(tt, pos);
		memcpy(tree[pos]->hash, tt, TIGER_SIZE);
		UpdateNode((pos - 1) / 2);
		if(tree[pos]->valid) {
			tree[2*pos+1]->valid = true;
			if(tree[2*pos+2]) tree[2*pos+2]->valid = true;
		}
	}
	*/
}

//6ae4626060804aa1bff5d9841824e017afe9940e2348eefb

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
