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
	period_hubhist_clean.Set(5 * 60 * 1000); //5 minutes
	period_nodeinfo.Set(60 * 1000); //1 minute
	period_direct.Set(30 * 1000); //30 sec
	direct = settings.net.direct_able == 1;
}

void NetManager::DispatchPing()
{
}

G2Node* NetManager::RandomNeighborHub()
{
	MLock lock(mx_net);
	std::vector <G2Node*> hubs;
	for(std::vector<G2Node*>::iterator ni = neighbors.begin(); ni != neighbors.end(); ni++) {
		if((*ni)->Type() == HUB && (*ni)->IsG2Mode()){
			hubs.push_back(*ni);
		}
	}
	
	if(hubs.empty()) return 0;
				
	return hubs[rand()%hubs.size()];
}

void NetManager::GetNeighborsInfo(std::vector<G2NodeInfo>& vec)
{
	MLock lock(mx_net);
	std::vector<G2Node*>::iterator i;
	for(i = neighbors.begin(); i != neighbors.end(); i++){
		G2NodeInfo inf;
		inf.node_info = (*i)->Info();
		inf.g2mode = (*i)->IsG2Mode();
		inf.connecting = (*i)->IsConnecting();
		inf.handshaking = (*i)->IsHandshaking();
		vec.push_back(inf);
	}
}

void NetManager::GetNeighbors(std::vector<address4>& vec)
{
	MLock lock(mx_net);
	for(std::vector<G2Node*>::iterator ni = neighbors.begin(); ni != neighbors.end(); ni++) {
		if((*ni)->Type() == HUB && (*ni)->IsG2Mode()){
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
	p_udp->Start();
}

void NetManager::Tic()
{
	
	if(period_nodeinfo.Set()) {
		UpdateLNI();
		UpdateKHL();
	}
	
	if(period_direct.Set() && local_node_info.address) {
		Packet_PI pi;
		pi.address = local_node_info.address;
		pi.udp = true;
		Dispatch(G2Packet(&pi), HUB);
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
	
	//Connect to new hubs
	if(active && neighbors.size() < max_hubs) {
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
				neighbors.push_back(new G2Node(this, *i));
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
}

void NetManager::OnPacketPI(const G2Packet& packet, RequestSender* p_sender)
{
	Packet_PI pi(packet);
	if(G2Node* p = dynamic_cast<G2Node*>(p_sender))
	{
		//std::cout << "TCP ping udp: " << pi.udp << "   relay: " << pi.relay << std::endl;
		if(pi.udp && !pi.relay){
			Packet_PI relay_pi = pi;
			relay_pi.relay = true;
			G2Packet pk(&relay_pi);
			//relay_pi.Pack(pk);
			///Dispatch(pk); //TODO to hubs
		}
		else if (pi.udp && pi.relay){
			Packet_PO po;
			po.relay = true;
			G2Packet pk(&po);
			//po.Pack(pk);
			p_udp->Send(pk, pi.address);
			
		}
		else if (!pi.udp && !pi.relay){
			Packet_PO po;
			po.relay = false;
			G2Packet pk(&po);
			//po.Pack(pk);
			p->Send(pk);
		}
	}
	else{
		if(!pi.udp && !pi.relay){
			Packet_PO po;
			po.relay = false;
			p_udp->Send(G2Packet(&po), p_sender->Address());
		}
		else{
			std::cout << "UDP ping udp: " << pi.udp << "   relay: " << pi.relay << std::endl;
			std::cout << AddrToStr(pi.address) << std::endl;
			packet.Show();
		}
	}
}

void NetManager::OnPacketPUSH(const G2Packet& packet)
{
	Packet_PUSH push(packet);
	
	if(push.guid != local_node_info.guid) {
		verb.fix << "Pushed wrong guid" << verb.flush;
		return;
	}
	
	verb.bas << "Connecting to " << AddrToStr(push.address) << " by push request" << verb.flush;
	
	gatekeeper.Connect(push.address.ip, push.address.port, local_node_info.guid);
}

void NetManager::UpdateKHL()
{
	std::vector<G2Node*>::iterator i;
	MLock lock(mx_net);
	int count = 0;
	for(i = neighbors.begin(); i != neighbors.end(); i++)
		if((*i)->IsG2Mode()) count++;
	if(count < 2) return;
	
	verb.dev << "Updating KHL" << verb.flush;
	for(i = neighbors.begin(); i != neighbors.end(); i++){
		if( ! (*i)->IsG2Mode() ) continue;
		Packet_KHL khl;
		khl.timestamp = time(0);
	
		std::vector< std::pair<address4, uint32> > hubs;
		hub_cache.GetTopHubs(hubs, 15);
		for(std::vector< std::pair<address4, uint32> >::iterator it_hubs = hubs.begin(); it_hubs != hubs.end(); it_hubs++) {
			NodeInfo h;
			h.address = it_hubs->first;
			h.timestamp = it_hubs->second;
			khl.hubs.push_back(h);
		}
		std::vector<G2Node*>::iterator j;
		for(j = neighbors.begin(); j != neighbors.end(); j++){
			if( ! (*j)->IsG2Mode() ) continue;
			
			if(i != j){
				NodeInfo nh = (*j)->Info();
				khl.neighbours.push_back(nh);
			}
		}
		G2Packet pk_khl (&khl);
		(*i)->Send(pk_khl);
		
	}

}

void NetManager::UpdateLNI(){
	verb.dev << "Updating LNI" << verb.flush;
	Packet_LNI lni;
	lni.address = local_node_info.address;
	lni.guid = local_node_info.guid;
	lni.vendor = local_node_info.vendor;
	lni.lib_status = local_node_info.lib_status;
	lni.hub_status = local_node_info.hub_status;
	G2Packet pk(&lni);
	
	std::vector<G2Node*>::iterator i;
	Dispatch(pk, LEAF|HUB);
}

void NetManager::Dispatch(const G2Packet& pk, NodeType node_type)
{
	//TODO flags: hubs, leaves, all...
	MLock lock(mx_net);
	std::vector<G2Node*>::iterator i;
	for( i = neighbors.begin(); i != neighbors.end(); i++){
		if((*i)->IsG2Mode()) 
			(*i)->Send(pk);
	}
		
}

void NetManager::OnPacketKHL(const G2Packet& packet, G2Node* p_node)
{
	assert(p_node);	
	Packet_KHL khl(packet);
	
	
	std::vector<NodeInfo>::const_iterator i;
	for(i = khl.hubs.begin(); i != khl.hubs.end(); i++)
		hub_cache.Add(i->address, i->timestamp);
	
	for(i = khl.neighbours.begin(); i != khl.neighbours.end(); i++) {
		
		//if( !i->guid ) continue;
		HubInfo hi;
		hi.p_gate = p_node;
		hi.guid = i->guid;
		hi.address = i->address;
		hi.timestamp = i->timestamp;
		hub_cache.Add(hi);
		//if(i->address) route_cache.Add(HubInfo(i->address, p_node));
		//else if(i->guid) route_cache.Add(HubInfo(i->guid, p_node));
	}

	active = true;
	
	//nh_cache.Update(khl.neighbours, p_sender->Info());

}

void NetManager::OnPacketQA(const G2Packet& packet, RequestSender* p_sender)
{
//	p_packet->Show();
//	if(dynamic_cast<G2Node*>(p_sender)) {
//		std::cout << "TCP" << std::endl;
//	}
//	else std::cout << "UDP" << std::endl;

	Packet_QA qa(packet);
	

	
	address4 hub_addr = qa.from_address ? qa.from_address : p_sender->Address();
	if(qa.retry_after)
		hub_cache.UpdateRetryTime(hub_addr, qa.retry_after);
	else
		hub_cache.Update(hub_addr);
	
	for(std::map<address4, uint32>::iterator i = qa.try_hubs.begin(); i != qa.try_hubs.end(); i++) {
		HubInfo hi;
		hi.address = i->first;
		hi.timestamp = i->second;
		hub_cache.Add(hi);
	}
	
	search_manager.OnQueryAcknowledge(qa, p_sender->Address());
	verb.dev << "Hub " << AddrToStr(hub_addr) << " has acknowledged search operation" << verb.flush;
}

void NetManager::OnPacketKHLR(const G2Packet& packet, RequestSender* p_sender)
{
	verb.dev << "UDP KHLR (" << AddrToStr(p_sender->Address()) << ")" << verb.flush;
	Packet_KHL khl;
	khl.timestamp = time(0);

	std::vector< std::pair<address4, uint32> > hubs;
	hub_cache.GetTopHubs(hubs, 15);
	
	for(std::vector< std::pair<address4, uint32> >::iterator it_hubs = hubs.begin(); it_hubs != hubs.end(); it_hubs++) {
		NodeInfo h;
		h.address = it_hubs->first;
		h.timestamp = it_hubs->second;
		khl.hubs.push_back(h);
	}
	
	MLock lock(mx_net);
	std::vector<G2Node*>::iterator j;
	for(j = neighbors.begin(); j != neighbors.end(); j++){
		if( ! (*j)->IsG2Mode() ) continue;
		
		NodeInfo nh = (*j)->Info();
		khl.neighbours.push_back(nh);
	}
	
	G2Packet pk_khl(&khl);
	pk_khl.SetType(G2_PACKET_KHLA);
	
	p_sender->Send(pk_khl);
}

void NetManager::Shutdown()
{
	mx_net.Lock();
	std::vector<G2Node*> vec = neighbors;
	mx_net.Unlock();
	
	for(int i = 0; i < vec.size(); i++)
		vec[i]->Close();
}

void NetManager::OnPacketQKA(const G2Packet& packet, RequestSender* p_sender)
{
	Packet_QKA qka(packet);
	
	address4 addr = qka.queried_address ? qka.queried_address : p_sender->Address();
	
	search_manager.OnQueryKey(addr, qka.query_key);
	
	hub_cache.UpdateQueryKey(addr, qka.query_key);
	//qkey_waiting.erase(addr);
	//verbose.Print("Updated query key for " + AddrToStr(addr), Verbose::ADV );
	//std::cout << "GOT KEY: " << AddrToStr(addr) << " ";
	//PrintHex((byte*)&qka.query_key, 4);
}

void NetManager::OnPacketPO(const G2Packet& packet)
{
	Packet_PO po(packet);
	if(po.relay) {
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
			OnPacketPO(packet);
			break;
		case G2_PACKET_Q2:
			lib.OnSearch(packet, p_sender);
			break;
		case G2_PACKET_QH2:
			search_manager.OnQueryHit(Packet_QH2(packet));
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
			verb.fix << "packet type " << PacketName(packet.Type()) << " not supported." << verb.flush;
			//p_packet->Show();
	}
	
	return true;
}

