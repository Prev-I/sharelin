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

#include "base32.h"
#include "libitem.h"

std::string LibItem::FullName() const
{
	return path;
}


std::string LibItem::Name() const
{
	int pos = path.find_last_of('/');
	if(pos == std::string::npos) return path;
	return path.substr(pos + 1);
}

QueryHit LibItem::Hit(byte interest) const{
	QueryHit hit;
	hit.available = true;
	hit.size = size;//Size();
	hit.group = 0;
	if(interest & Interest::PFS) hit.partial = false;
	//if(interest & Interest::DN) 
		hit.dn = Name();
	hit.sha1 = sha1;
	hit.md5 = md5;
	hit.ttr = ttr;
	hit.bp = bp;
	hit.ed2k = ed2k;
/*	std::cout << "HIT" << std::endl;
	std::cout << hit.dn << std::endl;
	std::cout << hit.size << std::endl;
	std::cout << hit.hash_sha1.GetBase32() << std::endl;
	std::cout << hit.hash_md5.GetHex() << std::endl;
	std::cout << hit.hash_ttr.GetBase32() << std::endl;
	std::cout << hit.hash_bp.GetBase32() << std::endl;
*/
	return hit;

}
