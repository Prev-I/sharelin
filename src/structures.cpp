/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010 Andrey Stroganov <wieldar@gmail.com>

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

#include "structures.hpp"
#include "g2packet/g2packet.hpp"

void ExtractUrn(const G2::Packet& urn, Hashes::SHA1& sha1, Hashes::TTR& ttr, Hashes::MD5& md5, Hashes::ED2K& ed2k)
{
	assert(urn.type == G2::PacketType::URN);

	const G2::Payload& pl = urn.payload;

	if(pl.size() < 5) return;


	if(std::memcmp(pl.data(), "sha1\0", 5) == 0 && pl.size() == 5 + Hashes::SHA1::Size())
 		sha1.Assign(pl.begin() + 5);

	else if(std::memcmp(pl.data(), "ttr\0", 4) == 0 && pl.size() == 4 + Hashes::TTR::Size())
 		ttr.Assign(pl.begin() + 4);

	else if(std::memcmp(pl.data(), "tree:tiger/\0", 12) == 0 && pl.size() == 12 + Hashes::TTR::Size())
 		ttr.Assign(pl.begin() + 12);

	else if(std::memcmp(pl.data(), "bp\0", 3) == 0 && pl.size() == 3 + Hashes::BP::Size())
	{
		Hashes::BP bp;
		bp.Assign(pl.begin() + 3);
		bp.Split(sha1, ttr);
	}

	else if(std::memcmp(pl.data(), "md5\0", 4) == 0 && pl.size() == 4 + Hashes::MD5::Size())
 		md5.Assign(pl.begin() + 4);

	else if(std::memcmp(pl.data(), "ed2k\0", 5) == 0 && pl.size() == 5 + Hashes::ED2K::Size())
 		ed2k.Assign(pl.begin() + 5);
}

bool operator< (const HubWithKey& hub1, const HubWithKey& hub2)
{
	return hub1.endpoint < hub2.endpoint;
}

