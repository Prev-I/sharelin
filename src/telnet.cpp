/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov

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


#include "telnet.h"
#include "statistics.h"
#include "misc.h"
#include "uicommons.h"

extern bool shutdown;
extern Statistics statistics;


class TelnetClient: public ui::Client
{
	void OnReceive();
	void OnReceiveString(const std::string& str);
	void OnCommand_SET(ui::Command rq);
	void ProceedRequest(ui::Command rq);

protected:
	void OnDataArrived();
	
public:
	void ShowPromt();
	~TelnetClient() { Close(); }
};

/*void Telnet::OnAcceptClient(AsyncSocket* p_askt) 
{
	TelnetClient* p = new TelnetClient;
	p->Assign(p_askt);
	//ui_server.AttachClient(p);
	p->SetEndOfInput("\n");
	p->ShowPromt();
}
*/
	
void Telnet::OnClientConnected(ui::Client* p)
{
	TelnetClient* p_tc = dynamic_cast<TelnetClient*>(p);
	assert(p_tc);
	p_tc->ShowPromt();
}

ui::Client* Telnet::CreateClient()
{
	return new TelnetClient;
}

void TelnetClient::ShowPromt()
{
	SendString("Sharelin> ");
}

void TelnetClient::OnCommand_SET(ui::Command rq)
{
	if(rq.Has(ui::key_verb))
		verb.SetLevel(rq.GetInt(ui::key_verb));
}

void TelnetClient::ProceedRequest(ui::Command rq)
{
	const std::string cmd = rq.GetCommand();
	if(cmd == ui::key_set) {
			if(rq.Has(ui::key_verb))
				verb.SetLevel(rq.GetInt(ui::key_verb));
	}
	else if (cmd == ui::key_statistics) {
		SendString("Uptime: " + ToString(time(0) - statistics.time_started) + "s\r\n");
		SendString("Max uptime: " + ToString(statistics.max_uptime) + "s\r\n");
		SendString("Uploaded: " + ToString(statistics.upload / 1024) + "Mb\r\n");
		SendString("Total uploaded: " + ToString(statistics.total_upload / 1024) + "Mb\r\n");
		SendString("Active uploads: " + ToString(upload_manager.CountUploads() - upload_manager.QueueSize()) + "\r\n");
		SendString("Queued uploads: " + ToString(upload_manager.QueueSize()) + "\r\n");
		SendString("Bandwidth in: " + ToString(traf_manager.GetAvrIn() / 1024) + "Kbps\r\n");
		SendString("Bandwidth out: " + ToString(traf_manager.GetAvrOut() / 1024) + "Kbps\r\n");
		
/*		std::vector<UploadInfo> inf;
		upload_manager.GetUploadsInfo(inf);
		std::string upload_nicks;
		for(int i = 0; i < inf.size(); i++)
		SendString("*/
	}
	else if (cmd == ui::key_quit) {
		SendString("Bye\r\n");
		Close();
	}
	else if (cmd == ui::key_kill) {
		SendString("Bye\r\n");
		shutdown = true;
	}
	else if (cmd == ui::key_srch) {
		if(rq.Has(ui::key_dn)) {
			int id = 0;///CreateSearch(rq);
			if(id > 0) 
				SendString("Search created. ID: " + ToString(id) + "\r\n");
			else
				SendString("Can't create search\r\n");
		}
		else
			SendString("Please add DN parameter to start search\r\n");
	}
	else if (cmd == ui::key_del) {
		if(rq.Has(ui::key_dl) && download_manager.CancelDownload(rq.GetInt(ui::key_dl))) 
			SendString("Download removed\r\n");
		else
			SendString("Can't remove download\r\n");
		
		if(rq.Has(ui::key_srch)) {
			GUID guid;
			if(search_manager.Remove(rq.GetInt(ui::key_srch)))
				SendString("Search " + ToString(rq.GetInt(ui::key_srch)) + " deleted.\r\n");
			else
				SendString("Can't remove search\r\n");
		}
		else
			SendString("Can't remove search\r\n");
			
	}
	else if (cmd == ui::key_dl) {
		if(rq.Has(ui::key_srch) && rq.Has(ui::key_id)) {
			uint id = 0;///CreateDownload(rq.GetInt(ui::key_srch), rq.GetInt(ui::key_id));
			if(id > 0) 
					SendString("New download created. ID: " + ToString(id) + "\r\n");
				else
					SendString("Can't create download\r\n");
		}
		else
			SendString("Can't create download\r\n");
	}
	else if (cmd == ui::key_list) {
		/*
		if(rq.Has(ui::key_neighb)) {
			std::vector <G2NodeInfo> inf = net_manager.GetNeighborsInfo();
			SendString("G2 neighbors: \r\n");
			for(uint i = 0; i < inf.size(); i++) {
				std::string s = "   ";
				s += ToString(i+1) + ". " + AddrToStr(inf[i].node_info.address) + " ";
	
				if(inf[i].g2mode) s += "connected.";
				if(inf[i].connecting) s += "connecting.";
				if(inf[i].handshaking) s += "handshaking.";
				s+= "\r\n";
				SendString(s);
			}
		}
		
		if(rq.Has(ui::key_dl)) {
			std::vector<DownloadInfo> inf (download_manager.GetDownloadsInfo());
			SendString("Downloads: \r\n");
			for(uint i = 0; i < inf.size(); i++) {
				std::string s = "   ";
				s += ToString(i+1) + ". ";
				s += "id: " + ToString(inf[i].id) + "  ";
				s += "name: " + inf[i].file_name + "  ";
				s += "size: " + HumanReadable(inf[i].file_size) + "  ";
				s += "srcs: " + ToString(inf[i].downloaders) + "  ";
				s += "rate: " + ToString(inf[i].avr_in/1024) + "kbps" + "  ";
				s += "done: " + ToString(Progress(inf[i].total_chunks - inf[i].missing_chunks, inf[i].total_chunks)) + "%";
				s += "\r\n";
				SendString(s);
			}
		}
		
		if(rq.Has(ui::key_srch)) {
			if(rq.IsFlag(ui::key_srch)) {
				SearchesInfo searches;

				GetSearches(searches);
				
				if(searches.empty())
					SendString("There are no current searches\r\n");
				else {
					SearchesInfo::iterator is;
					for(is = searches.begin(); is != searches.end(); is++) {
						std::string s = "   ";
						s += "ID: " + ToString(is->first) + "  ";
						
						const SearchDescriptor& descr = is->second.first;
						const SearchStatus& stat = is->second.second;
						
						s += "dn: " + Trim(descr.dn) + "  ";
						
						if(descr.min) s+= "min: " + HumanReadable(descr.min) + "  ";
						
						if(descr.max && descr.max != INFINITY) 
							s += " max: " + HumanReadable(descr.max) + "  ";
						//			s += "dur: ";
						//if(stat.active) s += ToString(time(0) - stat.time_start);
						//else s += ToString(stat.time_stop - stat.time_start);
						//s += "  ";
						
						s += "hits: " + ToString(stat.hits) + "  ";
									if(stat.active) s += "ACT";
						else s += "FIN";
						
						s += "\r\n";
						
						SendString(s);
					}
				}
	
			} else {
				uint id = rq.GetInt(ui::key_srch);
				std::vector<SearchResult> results;
				if(search_manager.GetUserSearch(id, 0, 0, &results)) {
					std::map<Hashes::SHA1, std::vector<SearchResult> > map_sha1;
					for(std::vector<SearchResult>::iterator i = results.begin(); 
										   i != results.end(); i++)
						map_sha1[i->hit.sha1].push_back(*i);
					while(!map_sha1.empty()) {
						std::map<Hashes::SHA1, std::vector<SearchResult> >::iterator it_max = map_sha1.begin();
						std::map<Hashes::SHA1, std::vector<SearchResult> >::iterator i;
						uint min = 1000000; //little workaround
						for(i = map_sha1.begin(); i != map_sha1.end(); i++) {
							if(i->second.size() <= min) {
								min = i->second.size();
								it_max = i;
							}
						}
		
						std::string s = "   ";
						s += "ID: " + ToString(it_max->second[0].id) + "  ";
						s += "dn: " + it_max->second[0].hit.dn + "  ";
						s += "size: " + HumanReadable(it_max->second[0].hit.size) + "  ";
						s += "srcs: " + ToString(min);
						s += "\r\n";
						
						SendString(s);
						
						map_sha1.erase(it_max);
					}
				}
				else 
					SendString("Wrong search ID\r\n");
			}
		}
		
		if(rq.Has(ui::key_upl)) {
			std::vector<UploadInfo> inf(upload_manager.GetUploadsInfo());
			SendString("Uploads: \r\n");
			for(uint i = 0; i < inf.size(); i++) {
				std::string s = "   ";
				s += ToString(i+1) + ". ";
				s += "name: " + inf[i].file_name + "  ";
				if(inf[i].queued)
					s += "queued  ";
				else {
					s += "upld: " + HumanReadable(inf[i].size) + "  ";
					s += "rate: " + ToString(inf[i].avr_out/1024) + "kbps" + "  ";
				}
				s += "addr: " + IpToStr(inf[i].ip) + "  ";
				s += "nick: " + inf[i].nick;
				s += "\r\n";
				SendString(s);
			}
		}
		
		if(rq.Has(ui::key_hist)) {
			UploadManager::History hist = upload_manager.GetHistory();
			SendString("History: \r\n");
			int i = 1;
			UploadManager::History::iterator it_hist;
			for(it_hist = hist.begin(); it_hist != hist.end(); it_hist++, i++) {
				std::string s = "   ";
				s += ToString(i) + ". ";
				s += "name: " + it_hist->file_name + "  ";
				s += "upld: " + HumanReadable(it_hist->size) + "  ";
				s += "addr: " + IpToStr(it_hist->ip) + "  ";
				s += "nick: " + it_hist->nick;
				s += "\r\n";
				SendString(s);
			}
		}
		*/
		SendString("temporary disabled");
	}
	else SendString("Unknown command\r\n");
	ShowPromt();
}

void TelnetClient::OnDataArrived()
{
	std::string str;
	if(ReadExact(str, "\r\n")) {
		ui::Command rq;
		if(rq.FromString(Trim(str))) {
			try{
				ProceedRequest(rq);
			}
			catch (ui::bad_command) {
				SendString("Errors in request\r\n");
			}
		}
		else
			SendString("Can't parse request\r\n");
	}
}

void TelnetClient::OnReceive()
{
	char c = 0;
	Peek(&c, 1);

	if(c == 8 || c == 0x7F) {
		Receive(&c, 1);
		SendString(" ");
		//TODO: send backspace to client
	}
	else
		ui::Client::OnReceive();
}
