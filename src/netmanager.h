/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Sharelin Project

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

#ifndef NETMANAGER_H
#define NETMANAGER_H

#include <vector>
#include <map>
#include "thread.h"
#include "types.h"
#include "period.h"
#include <time.h>
#include <queue>

class G2Node;
class UdpTransceiver;
class RequestSender;
class HubCache;
class Discovery;

class NetManager {
	typedef std::vector<G2Node*> G2Neighbors;
	G2Neighbors neighbors;
	bool active;	
	UdpTransceiver* p_udp;
	std::queue<address4> hubs_queue;
	//std::map<address4, time_t> hubs_history;
	Mutex mx_net;
	//Mutex mx_hubs_history;
	//Period period_hubhist_clean;
	Period period_nodeinfo;
	Period period_direct;
	bool direct;
	

protected:
//	int CountNodes(NodeType type);
	void UpdateKHL();
	void UpdateLNI();
	void Connect(G2Node* p);
	G2Node* RandomNeighborHub();
	
	void OnPacketKHL(const G2Packet& khl, G2Node* p_node);
	void OnPacketKHLR(const G2Packet& khlr, RequestSender* p_node);
//	void OnPacketQ2(const G2Packet& packet, RequestSender* p_sender);
	//void OnPacketQH2(G2Packet* p_packet, RequestSender* p_sender);
	void OnPacketQKA(const G2Packet& qka, RequestSender* p_sender);
	void OnPacketQA(const G2Packet& qa, RequestSender* p_sender);
	void OnPacketPUSH(const G2Packet& push);
	void OnPacketPI(const G2Packet& pi, RequestSender* p_sender);
	void OnPacketPO(const G2Packet& po, RequestSender* p_sender);
	void DispatchPing();
	
public:
	void Dispatch(const G2Packet& pk, NodeType node_type);
	std::vector<G2NodeInfo> GetNeighborsInfo();
	void GetNeighbors(std::vector<address4>& vec);
	void UdpSend(const G2Packet& pk, const address4& addr);
	NetManager();
	bool Start();
	void Tic();
	bool OnPacket(const G2Packet& packet, RequestSender* p_node);
	address4 GetReturnAddress();
	void Shutdown();
	bool IsDirect();
	void OnHub(G2Node* p);

	
};

#endif //G2NETMANAGER_H
