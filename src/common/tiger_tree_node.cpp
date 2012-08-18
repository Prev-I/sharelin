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

#include <algorithm>

#include "tiger_tree_node.hpp"

TigerTreeNode::TigerTreeNode(const TigerTreeNode& node): 
	bytes_(0)
{
	*this = node;
}

TigerTreeNode& TigerTreeNode::operator=(const TigerTreeNode& node)
{
	if(this != &node) 
	{
		if(node.empty()) clear();
		else
		{
			if(!bytes_) create();
			std::copy(node.begin(), node.end(), bytes_);
		}
	}

	return *this;
}

void TigerTreeNode::clear()
{
	if(bytes_) 
	{ 
		delete bytes_;
		bytes_ = 0;
	}
}

