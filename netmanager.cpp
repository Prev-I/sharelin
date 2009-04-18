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

#include "netmanager.h"
#include "g2node.h"
#include "misc.h"
#include "types.h"
#include "transceiver.h"
#include "lib.h"
#include "hubcache.h"
#include "searchmanager.h"
#include "settings.h"
#include "verbose.h"
#include "hubcache.h"
#include "gatekeeper.h"
#include "lib.h"


extern Lib lib;
extern NodeInfo local_node_info;
extern Settings settings;
extern HubCache hub_cache;
extern Gatekeeper gatekeeper;
extern SearchManager search_manager;

NetManager::NetManager()
{
	p_udp = new UdpTransceiver(this);
	active = true;
//	period_hubhist_clean.Set(5 * 60 * 1000); //5 minutes
	period_nodeinfo.Set(60 * 1000); //1 minute
	period_direct.Set(30 * 1000); //30 sec
}

void NetManager::DispatchPing()
{
}

G2Node* NetManager::RandomNeighborHub()
{
	MLock lock(mx_net);
	std::vector <G2Node*> hubs;
	for(std::vector<G2Node*>::iterator ni = neighbors.begin(); ni != neighbors.end(); ni++) {
		if((*ni)->Type() == HUB && (*ni)->G2Mode()){
			hubs.push_back(*ni);
		}
	}
	
	if(hubs.empty()) return 0;
				
	return hubs[rand()%hubs.size()];
}

std::vector<G2NodeInfo> NetManager::GetNeighborsInfo()
{
	std::vector<G2NodeInfo> vec;
	std::vector<G2Node*>::iterator i;
	
	MLock lock(mx_net);
	for(i = neighbors.begin(); i != neighbors.end(); i++){
		G2NodeInfo inf;
		inf.node_info = (*i)->Info();
		inf.g2mode = (*i)->G2Mode();
		inf.connecting = (*i)->IsConnecting();
		inf.handshaking = (*i)->IsHandshaking();
		vec.push_back(inf);
	}
	
	return vec;
}

void NetManager::GetNeighbors(std::vector<address4>& vec)
{
	MLock lock(mx_net);
	for(std::vector<G2Node*>::iterator ni = neighbors.begin(); ni != neighbors.end(); ni++) {
		if((*ni)->Type() == HUB && (*ni)->G2Mode()){
			vec.push_back((*ni)->Address());
		}
	}
}

address4 NetManager::GetReturnAddress()
{
//	address4(settings.net.listen_ip, settings.net.listen_port);

	if(direct)
		return local_node_info.address;
	else {
		G2Node* p = RandomNeighborHub();
		
		if(p)
			return p->Info().address;
		else
			return address4();
	}
}

void NetManager::UdpSend(const G2Packet& pk, const address4& addr)
{
	p_udp->Send(pk, addr);
}

bool NetManager::Start()
{
	direct = settings.net.direct_able == 1;
	p_udp->Start();
}

void NetManager::Tic()
{
	
	if(period_nodeinfo.Set()) {
		UpdateLNI();
		UpdateKHL();
	}
	
	if(period_direct.Set() && local_node_info.address) {
		G2Packet pi(G2_PACKET_PI);
		
		G2Packet::iterator i = pi.AddPacket(G2_PACKET_UDP);
		i->Write32(local_node_info.address.ip);
		i->Write16(local_node_info.address.port);
		
		Dispatch(pi, HUB);
	}
	
	MLock lock(mx_net);
	
	//Tics
	for(std::vector<G2Node*>::iterator i = neighbors.begin(); i != neighbors.end(); i++)
		(*i)->Tic();
	
	//Delete closed
	for(std::vector<G2Node*>::iterator i = neighbors.begin(); i != neighbors.end();) {
		if( (*i)->IsClosed() ) {
			delete *i;
			i = neighbors.erase(i);
		}
		else
			i++;
	}
	
	int max_hubs = settings.net.max_hubs;
	
	if(active && neighbors.size() < max_hubs) {
		int need_hubs = max_hubs - neighbors.size();
		
		if(hubs_queue.size() < need_hubs)
			hub_cache.GetAllHubs(hubs_queue);
		
		if(hubs_queue.empty()) 
			verb.bas << "Hub list is empty. Help!" << verb.flush;
		else {
			while(neighbors.size() < max_hubs && !hubs_queue.empty()) {
				address4 addr = hubs_queue.front();
				hubs_queue.pop();
				std::vector<G2Node*>::iterator it_neighb;
				for(it_neighb = neighbors.begin(); it_neighb != neighbors.end(); it_neighb++) {
					if(addr == (*it_neighb)->Address() || addr.ip == (*it_neighb)->GetHostIp())
						continue;
				}
				neighbors.push_back(new G2Node(this, addr));
			}
		}
	}
	
/*	if(active && neighbors.size() < max_hubs) {
		std::vector<address4> hubs;
		hub_cache.GetAllHubs(hubs);
		
		std::vector<address4>::iterator i;
		for(i = hubs.begin(); i != hubs.end() && neighbors.size() < max_hubs; i++) {
			//We don't want to connect to someone twice
			std::vector<G2Node*>::iterator it_neighb;
			for(it_neighb = neighbors.begin(); it_neighb != neighbors.end(); it_neighb++) 
				if(*i == (*it_neighb)->Address() || i->ip == (*it_neighb)->GetHostIp())
					continue;
			
			//Don't try same hubs very often
			MLock lock_hist(mx_hubs_history);
			if(hubs_history.find(*i) == hubs_history.end()) {
				hubs_history[*i] = time(0);
			}
		}
		
		if(neighbors.empty()) {
			verb.bas << "Hub list is empty. Please populate it manually and check that your internet connection works properly." << verb.flush;
			active = false;
			exit(0);
		}
		
	}
	
	//Clean some old records in the history
	if(period_hubhist_clean.Set()) {
		MLock lock_hist(mx_hubs_history);
		std::map<address4, time_t>::iterator i;
		for(i = hubs_history.begin(); i != hubs_history.end();) {
			//if tried it more than hour ago
			if(i->second + 60 * 60 < time(0)) {
				std::map<address4, time_t>::iterator it_next = i;
				it_next++;
				hubs_history.erase(i);
				i = it_next;
			}
			else
				i++;
		}
	}
	
	//don't want to think about it now. If we have overflow, stupid handle it:
	MLock lock_hist(mx_hubs_history);
	while(hubs_history.size() > 10 * 1000) {
		verb.fix << "Overflow in net manager" << verb.flush;
		hubs_history.erase(hubs_history.begin());
	}
	*/
}

void NetManager::OnPacketPI(const G2Packet& pi, RequestSender* p_sender)
{
	//pi.Print();
	
	bool udp = false, relay = false;
	address4 udp_addr;
	
	for(G2Packet::const_iterator i = pi.packets_begin(); i != pi.packets_end(); i++) {
		switch (i->Type()) {
			case G2_PACKET_RELAY: relay = true; break;
			case G2_PACKET_UDP: {
				udp = true;
				udp_addr.ip = i->Read32();
				udp_addr.port = i->Read16(4);
				break;
			}
		}
	}
	
	if(G2Node* p = dynamic_cast<G2Node*>(p_sender))
	{
		if(udp && !relay){
			G2Packet relay_pi(pi);
			relay_pi.AddPacket(G2_PACKET_RELAY);
			Dispatch(relay_pi, HUB); //WARNING not tested
		}
		else if (udp && relay){
			G2Packet po(G2_PACKET_PO);
			po.AddPacket(G2_PACKET_RELAY);
			p_udp->Send(po, udp_addr);
		}
		else if (!udp && !relay){
			p->Send(G2Packet(G2_PACKET_PO));
		}
	}
	else{
		if(!udp && !relay){
			p_udp->Send(G2Packet(G2_PACKET_PO), p_sender->Address());
		}
		else{
			std::cout << "UDP ping udp: " << udp << "   relay: " << relay << std::endl;
			std::cout << AddrToStr(udp_addr) << std::endl;
			pi.Print();
		}
	}
}

void NetManager::OnPacketPUSH(const G2Packet& push)
{
	GUID guid;
	G2Packet::const_iterator i = push.Find(G2_PACKET_TO);
	if(i != push.packets_end()) i->Read(guid.bytes, 16);
	address4 addr(push.Read32(), push.Read16(4));
	
	if(guid != local_node_info.guid) {
		verb.fix << "Pushed wrong guid" << verb.flush;
		return;
	}
	
	verb.adv << "Connecting to " << AddrToStr(addr) << " by push request" << verb.flush;
	
	gatekeeper.Connect(addr.ip, addr.port, local_node_info.guid);
}

void NetManager::UpdateKHL()
{
	std::vector<G2Node*>::iterator i;
	MLock lock(mx_net);
	int count = 0;
	for(i = neighbors.begin(); i != neighbors.end(); i++)
		if((*i)->G2Mode()) count++;
	if(count < 2) return;
	
	verb.dev << "Updating KHL" << verb.flush;
	G2Packet::iterator it_child;
	for(i = neighbors.begin(); i != neighbors.end(); i++){
		if(!(*i)->G2Mode()) continue; //skip not nodes not in G2 mode
		G2Packet khl;
		
		it_child = khl.AddPacket(G2_PACKET_TS);
		it_child->Write32(time(0));
	
		std::vector< std::pair<address4, uint32> > hubs;
		hub_cache.GetTopHubs(hubs, 15);
		for(std::vector< std::pair<address4, uint32> >::iterator it_hubs = hubs.begin(); it_hubs != hubs.end(); it_hubs++) {
			it_child = khl.AddPacket(G2_PACKET_CH);
			it_child->Write32(it_hubs->first.ip);
			it_child->Write16(it_hubs->first.port);
			it_child->Write32(it_hubs->second);
			
		}
		
		std::vector<G2Node*>::iterator j;
		for(j = neighbors.begin(); j != neighbors.end(); j++){
			if( !(*j)->G2Mode() ) continue; //hubs only
			
			if(i != j){
				const NodeInfo& info = (*j)->Info();
				it_child = khl.AddPacket(G2_PACKET_NH);
				it_child->Write32(info.address.ip);
				it_child->Write16(info.address.port);
				//TODO add more data
			}
		}
		(*i)->Send(khl);
		
	}

}

void NetManager::UpdateLNI(){
	verb.dev << "Updating LNI" << verb.flush;

	// Update local information
	//local_node_info.hub_status.leaves = CountNodes(LEAF);
	//local_node_info.hub_status.max_leaves = settings.net.hub_leaves;

	// Notify neighbors
	G2Packet lni(G2_PACKET_LNI);
	
	G2Packet::iterator i = lni.AddPacket(G2_PACKET_NA);
	i->Write32(local_node_info.address.ip);
	i->Write16(local_node_info.address.port);
	
	lni.AddPacket(G2_PACKET_GU, local_node_info.guid.bytes, 16);
	lni.AddPacket(G2_PACKET_V, local_node_info.vendor, 4);
	
	//WARNING sending HS. Needs testing
	//if(hub.Active()) lni.AddPacket(G2_PACKET_HS, CountNodes(LEAF), 2);
	
//	lni.Print();
	
	Dispatch(lni, HUB);
}

void NetManager::Dispatch(const G2Packet& pk, NodeType node_type)
{
	//TODO flags: hubs, leaves, all...
	MLock lock(mx_net);
	std::vector<G2Node*>::iterator i;
	for( i = neighbors.begin(); i != neighbors.end(); i++){
		if( !(*i)->G2Mode() ) continue;
		if((*i)->Type() & node_type) 
			(*i)->Send(pk);
	}
		
}

void NetManager::OnPacketKHL(const G2Packet& khl, G2Node* p_node)
{
	assert(p_node);	
	
	uint32 time_stamp = time(0);
	for(G2Packet::const_iterator i = khl.packets_begin(); i != khl.packets_end(); i++) {
		if(i->Type() == G2_PACKET_TS) time_stamp = i->Read32();
		else if(i->Type() == G2_PACKET_NH || i->Type() == G2_PACKET_CH) {
			HubInfo inf;
			inf.address = address4(i->Read32(), i->Read16(4));
			inf.timestamp = (i->Type() == G2_PACKET_CH) ? i->Read32(6) : 0; //TODO fix timestamp
			for(G2Packet::const_iterator inh = i->packets_begin(); inh != i->packets_end(); inh++) {
				if(inh->Type() == G2_PACKET_GU) inh->Read(inf.guid.bytes, 16);
				//TODO other packets
			}
			hub_cache.Add(inf);
			//TODO don't forget p_gate if it's neighbor;
		}
		
	}

	active = true;
}

void NetManager::OnPacketQA(const G2Packet& qa, RequestSender* p_sender)
{
	search_manager.OnQueryAcknowledge(qa, p_sender->Address());
	verb.dev << "Hub " << AddrToStr(p_sender->Address()) << " has acknowledged search operation" << verb.flush;
}

void NetManager::OnPacketKHLR(const G2Packet& packet, RequestSender* p_sender)
{
	verb.dev << "UDP KHLR (" << AddrToStr(p_sender->Address()) << ")" << verb.flush;
	
	G2Packet khla(G2_PACKET_KHLA);
	
	khla.AddPacket(G2_PACKET_TS, time(0), 4);
	
	std::vector< std::pair<address4, uint32> > hubs;
	hub_cache.GetTopHubs(hubs, 15);
	for(std::vector< std::pair<address4, uint32> >::iterator it_hubs = hubs.begin(); it_hubs != hubs.end(); it_hubs++) {
		G2Packet::iterator i = khla.AddPacket(G2_PACKET_CH);
		i->Write32(it_hubs->first.ip);
		i->Write16(it_hubs->first.port);
		i->Write32(it_hubs->second);
	}
	
	MLock lock(mx_net);
	std::vector<G2Node*>::iterator i;
	for(i = neighbors.begin(); i != neighbors.end(); i++){
		if( !(*i)->G2Mode()) continue;
		G2Packet::iterator inh = khla.AddPacket(G2_PACKET_NH);
		NodeInfo nh = (*i)->Info();
		
		inh->Write32(nh.address.ip);
		inh->Write16(nh.address.port);
		
	}
}

void NetManager::Shutdown()
{
	mx_net.Lock();
	std::vector<G2Node*> vec = neighbors;
	mx_net.Unlock();
	
	for(int i = 0; i < vec.size(); i++)
		vec[i]->Close();
}

void NetManager::OnPacketQKA(const G2Packet& qka, RequestSender* p_sender)
{
	uint32 qkey = 0;
	address4 queried_address = p_sender->Address();
	
	for(G2Packet::const_iterator i = qka.packets_begin(); i != qka.packets_end(); i++) {
		switch(i->Type()) {
			case G2_PACKET_QK: qkey = i->Read32(); break;
			case G2_PACKET_QNA: 
				queried_address.ip = i->Read32();
				queried_address.port = i->PayloadSize() == 4 ? 0 : i->Read16();
				break;
			//TODO other packets
		}
	}
	
	search_manager.OnQueryKey(queried_address, qkey);
	hub_cache.UpdateQueryKey(queried_address, qkey);
}

void NetManager::OnPacketPO(const G2Packet& po, RequestSender* p_sender)
{
	//std::cout << "HERE" << std::endl;
//	exit(0);
	if(po.Find(G2_PACKET_RELAY) != po.packets_end() && dynamic_cast<RequestSenderUdp*>(p_sender)) {
		if(settings.net.direct_able == 0 && !direct) {
			verb.bas << "We are able to accept UDP" << verb.flush;
			direct = true;
		}
	}	
}

bool NetManager::IsDirect()
{
	return direct;
}

bool NetManager::OnPacket(const G2Packet& packet, RequestSender* p_sender)
{
	/*if(dynamic_cast<G2Node*>(p_sender)) 
		verb.all << "TCP >> " << PacketName(packet.Type()) << " (" << AddrToStr(p_sender->Address()) << ")" << verb.flush;
	else 
		verb.all << "UDP >> " << PacketName(packet.Type()) << " (" << AddrToStr(p_sender->Address()) << ")" << verb.flush;*/
	
//	if(p_packet->Type() != G2_PACKET_Q2) 
//		p_packet->Show();
	
	switch(packet.Type()){
		case G2_PACKET_PI:
			OnPacketPI(packet, p_sender);
			break;
		case G2_PACKET_PO:
			OnPacketPO(packet, p_sender);
			break;
		case G2_PACKET_Q2:
			lib.OnSearch(packet, p_sender);
			break;
		case G2_PACKET_QH2:
			search_manager.OnQueryHit(packet);
//			OnPacketQH2(p_packet, p_sender);
			break;
		case G2_PACKET_PUSH:
			OnPacketPUSH(packet);
			break;
		case G2_PACKET_KHL:
			OnPacketKHL(packet, dynamic_cast<G2Node*>(p_sender));
			break;
		case G2_PACKET_QKA:
			OnPacketQKA(packet, p_sender);
			break;
		case G2_PACKET_QA:
			OnPacketQA(packet, p_sender);
			break;
		case G2_PACKET_KHLR:
			OnPacketKHLR(packet, p_sender);
			break;
		
		default:
			verb.fix << "packet type " << NAME_TO_STRING(packet.Type()) << " not supported." << verb.flush;
			//p_packet->Show();
	}
	
	return true;
}

