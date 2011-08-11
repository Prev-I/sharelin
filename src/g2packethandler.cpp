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
#include "search/criteria.hpp"
#include "share/interface.hpp"
#include "settings.hpp"
#include "g2tools.hpp"
#include "foreach.hpp"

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
			onPacketQ2(pk, ep, proto);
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

void G2PacketHandler::onPacketQ2(const G2::Packet& pk, ip::Endpoint ep, ip::protocol::Type proto)
{
	srch::Criteria criteria;
	ip::Endpoint returnEndpoint;
	Guid guid;
	std::string dn;

	G2::Reader r(pk);
	bool searchUrn = false;

	while( r.Next() )
	{
		switch ( r.Type() )
		{
			case G2::DN: 
			{
				G2::Reader rdn( r.Child() );
				dn.resize(rdn.BytesLeft());
				rdn.Read(&dn[0], dn.size());
				break;
			}
			case G2::UDP: returnEndpoint = ip::Endpoint(r.Child().Pod<uint32>(), r.Child().Pod<uint16>(4)); break;
			case G2::URN:
			{
				searchUrn = true;
				g2::extractUrn(r.Child(), criteria.sha1, criteria.ttr, criteria.md5, criteria.ed2k);
				break;
			}
		}
	}

	r.Read(guid.bytes(), 16);

	share::Container results;

	if( searchUrn )
	{
		//std::cout << "." << std::flush;
		share::WeakInfo inf = app::getShare()->findHashes(criteria.sha1, criteria.ttr, criteria.ed2k, criteria.md5); 
		if (inf)
		{ 
			app::getShare()->hit(inf);
			results.push_back(inf);
			verb2::g2 << "Successful hit: " << inf->title() << std::endl;
		}
	}
	else if(!dn.empty())
		app::getShare()->findDn(dn, results, 30);

	if( results.empty() ) return;
	
	G2::Packet qh;
	G2::Writer w(qh);

	w.Begin( G2::QH2 );
		w.Begin( G2::NA );
			w.Pod(app::g2net()->selfEndpoint().address.value);
			w.Pod(app::g2net()->selfEndpoint().port);
			//std::cout << endpoint << std::endl;
		w.Close( G2::NA );

		w.Begin( G2::GU );
			w.Write( app::guid().bytes(), 16 );
		w.Close( G2::GU );

		std::vector <G2Node::Ptr> hubs;
		app::g2net()->CopyHubs(std::back_inserter(hubs));
		foreach (G2Node::Ptr h, hubs)
		{
			const ip::Endpoint ep = h->info().endpoint;
			w.Begin(G2::NH);
				w.Pod(ep.address.value);
				w.Pod(ep.port);
			w.Close(G2::NH);
		}

		w.Begin( G2::UPRO );
			w.Begin( G2::NICK );
				w.Write( app::settings()->general.userName );
			w.Close( G2::NICK );
		w.Close( G2::UPRO );	

		for(uint i = 0; i < results.size(); ++i)
		{
			const share::WeakInfo& inf = results[i];

			w.Begin( G2::H );
			if( !inf->sha1.empty() && !inf->ttr.empty() )
			{
				Hashes::BP bp( inf->sha1, inf->ttr );
				g2::addUrn( w, "bp", bp.bytes(), Hashes::BP::size() );
			}
			else if( !inf->sha1.empty() )
				g2::addUrn( w, "sha1", inf->sha1.bytes(), Hashes::SHA1::size() );
			else if( !inf->ttr.empty() )
				g2::addUrn( w, "ttr", inf->ttr.bytes(), Hashes::TTR::size() );

			if( !inf->ed2k.empty() )
				g2::addUrn( w, "ed2k", inf->ed2k.bytes(), Hashes::ED2K::size() );
			if( !inf->md5.empty() )
				g2::addUrn( w, "md5", inf->md5.bytes(), Hashes::MD5::size() );

			w.Begin( G2::URL );
			w.Close( G2::URL );

			w.Begin( G2::SZ );
				w.Pod( inf->size );
			w.Close( G2::SZ );

			w.Begin( G2::DN );
				w.Write( inf->title() );
			w.Close( G2::DN );

			w.Close( G2::H );
		}
				
		w.Pod( char(0) );
		w.Write( guid.bytes(), 16 );
	w.Close( G2::QH2 );

	if( returnEndpoint.empty() ) app::g2net()->Send( qh, ep, ip::protocol::TCP );
	else app::g2net()->Send( qh, returnEndpoint, ip::protocol::UDP );
}


