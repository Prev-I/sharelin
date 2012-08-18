/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2011  Andrey Stroganov <savthe@gmail.com>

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

#include "tiger_tree_base.hpp"

TigerTreeBase::TigerTreeBase(): 
	totalBlocks_(0),
	blockSize_(0)
{
}

void TigerTreeBase::clear()
{
	tree_.clear();
	totalBlocks_ = 0;
	blockSize_ = 0;
}

void TigerTreeBase::init(file_offset_t fileSize, size_t maxDepth)
{
	totalBlocks_ = (fileSize % TIGER_BLOCK_SIZE) ? fileSize / TIGER_BLOCK_SIZE + 1 : fileSize / TIGER_BLOCK_SIZE;
	
	uint depth = 1;
	for(uint i = 1; i < totalBlocks_; i *= 2) 
		++depth; 
	
	blockSize_ = TIGER_BLOCK_SIZE;
	while(maxDepth && maxDepth < depth) 
	{
		--depth;
		blockSize_ *= 2;
		totalBlocks_ = totalBlocks_ % 2 ? (totalBlocks_ + 1) / 2 : totalBlocks_ / 2;
	}

	uint nodes = 0;
	for(uint i = 1, j = 1; i <= depth; ++i, j *= 2) nodes += j;
	
	//std::cout << "size: " << sz << " height: " << height << " nodes: " << nodes << " bottom:"<<bottom << " blocks: " << total_blocks << std::endl; 
	
	assert(nodes);

	tree_.resize(nodes);
	tree_[0].create();
	
	for(uint i = 0; i < totalBlocks_; ++i)
	{
		uint node = tree_.size() / 2 + i;
		do
		{
			if(tree_[node].empty())
				tree_[node].create();
			node = (node - 1) / 2;
		} while(node);
	}
}
