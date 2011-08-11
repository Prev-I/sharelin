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

#include "g2packethandler.hpp"
#include "verb.hpp"
#include "app.hpp"
#include "g2net.hpp"
#include "search/manager.hpp"

G2PacketHandler& G2PacketHandler::instance()
{
	static G2PacketHandler obj;
	return obj;
}

void G2PacketHandler::handle(const G2::Packet& pk, ip::Endpoint ep, ip::protocol::Type proto)
{
	G2::Reader r(pk);

	switch (r.Type())
	{
		case G2::PO:
			app::g2net()->onPacketPO(pk, ep, proto);
			break;
		case G2::PUSH:
			app::g2net()->onPacketPUSH(pk, ep, proto);
			break;
		case G2::Q2:
			app::g2net()->onPacketQ2(pk, ep, proto);
			break;
		case G2::QKA:
			app::searches()->onPacketQKA(pk, ep, proto);
			break;
		case G2::QH2:
			app::searches()->onPacketQH2(pk, ep, proto);
			break;
		case G2::QA:
			app::searches()->onPacketQA(pk, ep, proto);
			break;

		/*
		default: 
			verb1::g2 << "Unhandled packet " << StaticName::toString(r.Type()) << " from node " 
			 << endpoint << " via " << (proto == ip::protocol::UDP ? "UDP" : "TCP") << std::endl;
			 */
	}
}

