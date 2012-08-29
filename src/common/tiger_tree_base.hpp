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

#ifndef TIGER_TREE_BASE_HPP
#define TIGER_TREE_BASE_HPP

#include <vector>

#include "tiger_tree_node.hpp"
#include "types.hpp"

class TigerTreeBase
{
protected:
	enum { node_size = TigerTreeNode::size };
	enum { TIGER_BLOCK_SIZE = 1024 };

	typedef file_offset_t size_type;

	TigerTreeBase();
	void init(size_t, size_t);
	void create_nodes();

	std::vector <TigerTreeNode> tree_;
	size_t totalBlocks_;
	size_t blockSize_;
	void clear();

private:
};

#endif //TIGER_TREE_BASE_HPP

