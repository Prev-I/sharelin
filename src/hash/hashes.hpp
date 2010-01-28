/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#ifndef HASHES_HPP
#define HASHES_HPP

#include "hash.hpp"

namespace Hashes {

struct type_sha1{};
struct type_md5{};
struct type_ttr{};
struct type_bp{};
struct type_ed2k{};

typedef Hash<type_md5, 16> MD5;
typedef Hash<type_ed2k, 16> ED2K;
typedef Hash<type_sha1, 20> SHA1;
typedef Hash<type_ttr, 24> TTR;
typedef Hash<type_bp, 44> BP;


BP ComposeBP(const SHA1& sha1, const TTR& ttr);
void DecomposeBP(const BP& bp, SHA1& sha1, TTR& ttr);

} //namespace Hashes

#endif //HASHES_HPP
