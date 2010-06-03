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

#ifndef PACKETTYPE_HPP
#define PACKETTYPE_HPP

#include "staticname.hpp"

namespace G2
{
	namespace PacketType
	{
		typedef uint64 Type;

		const Type NONE = 	0;
		const Type LNI = 	StaticName::Encoder<'L', 'N', 'I'>::result;
		const Type V = 		StaticName::Encoder<'V'>::result;
		const Type GU = 	StaticName::Encoder<'G', 'U'>::result;
		const Type NA = 	StaticName::Encoder<'N', 'A'>::result;
		const Type QKA = 	StaticName::Encoder<'Q', 'K', 'A'>::result;
		const Type PI = 	StaticName::Encoder<'P', 'I'>::result;
		const Type UDP = 	StaticName::Encoder<'U', 'D', 'P'>::result;
		const Type RELAY = 	StaticName::Encoder<'R', 'E', 'L', 'A', 'Y'>::result;
		const Type PO = 	StaticName::Encoder<'P', 'O'>::result;
		const Type QKR = 	StaticName::Encoder<'Q', 'K', 'R'>::result;
		const Type QNA = 	StaticName::Encoder<'Q', 'N', 'A'>::result;
		const Type RNA = 	StaticName::Encoder<'R', 'N', 'A'>::result;
		const Type QK = 	StaticName::Encoder<'Q', 'K'>::result;
		const Type DN = 	StaticName::Encoder<'D', 'N'>::result;
		const Type SZR = 	StaticName::Encoder<'S', 'Z', 'R'>::result;
		const Type Q2 = 	StaticName::Encoder<'Q', '2'>::result;
		const Type QH2 =	StaticName::Encoder<'Q', 'H', '2'>::result;
		const Type H = 		StaticName::Encoder<'H'>::result;
		const Type URN = 	StaticName::Encoder<'U', 'R', 'N'>::result;
		const Type SZ = 	StaticName::Encoder<'S', 'Z'>::result;
		const Type NH = 	StaticName::Encoder<'N', 'H'>::result;
		const Type TO = 	StaticName::Encoder<'T', 'O'>::result;
		const Type PUSH = 	StaticName::Encoder<'P', 'U', 'S', 'H'>::result;
	}
}

#endif //PACKETTYPE_HPP

