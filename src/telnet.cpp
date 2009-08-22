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

extern bool globalShutdown;
extern StatisticsManager statisticsManager;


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
	~TelnetClient() { 
		if(!IsClosed())
			Close(); 
	}
};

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
		Statistics stats = statisticsManager.GetStatistics();
		SendString("Uptime: " + ToString(stats.Uptime()) + "s\r\n");
		SendString("Max uptime: " + ToString(stats.maxUptime) + "s\r\n");
		SendString("Uploaded: " + ui::HumanReadable(stats.nowUploaded) + "\r\n");
		SendString("Total uploaded: " + ui::HumanReadable(stats.totalUploaded) + "Mb\r\n");
		SendString("Active uploads: " + ToString(upload_manager.CountUploads() - upload_manager.QueueSize()) + "\r\n");
		SendString("Queued uploads: " + ToString(upload_manager.QueueSize()) + "\r\n");
		SendString("Bandwidth in: " + ToString(traf_manager.GetAvrIn() / 1024) + "Kbps\r\n");
		SendString("Bandwidth out: " + ToString(traf_manager.GetAvrOut() / 1024) + "Kbps\r\n");
		
	}
	else if (cmd == ui::key_quit) {
		SendString("Bye\r\n");
		Close();
	}
	else if (cmd == ui::key_kill) {
		SendString("Bye\r\n");
		globalShutdown = true;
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
		if(rq.Has(ui::key_dl) && download_manager.Cancel(rq.GetInt(ui::key_dl))) 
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
			std::vector<ID> ids = download_manager.GetIds();
			SendString("Downloads: \r\n");
			for(size_t i = 0; i < ids.size(); i++) 
			{
				DownloadInfo inf;
				if(!download_manager.GetDownloadInfo(ids[i], inf))
					continue;
				std::string s = "   ";
				s += ToString(i+1) + ". ";
				s += "id: " + ToString(ids[i]) + "  ";
				s += "name: " + inf.file_name + "  ";
				s += "size: " + ui::HumanReadable(inf.file_size) + "  ";
				s += "srcs: " + ToString(inf.downloaders.size()) + "  ";
				s += "rate: " + ToString(inf.avr_in/1024) + "kbps" + "  ";
				s += "done: " + (inf.status == Download::MOVE ? "Moving" : ToString(ui::Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size)) + "%");
				s += "\r\n";
				SendString(s);
			}
		}
		
		if(rq.Has(ui::key_srch)) {
			if(rq.IsFlag(ui::key_srch)) {
				SearchManager::IDList ids = search_manager.GetIDs();
				
				if(ids.empty())
					SendString("There are no current searches\r\n");
				else 
				{
					for(SearchManager::IDList::iterator i = ids.begin(); i != ids.end(); ++i)
					{
						ID id = *i;
						Search::Ptr pSearch;
						if(pSearch = search_manager.GetSearch(id))
						{
							const srch::Criteria descr = pSearch->GetCriteria();

							std::string s = "   ";
							s += "ID: " + ToString(id) + "  ";
							s += "dn: " + Trim(descr.dn) + "  ";
							if(descr.min) 
								s+= "min: " + ui::HumanReadable(descr.min) + "  ";
							if(descr.max && descr.max != INFINITY) 
								s += " max: " + ui::HumanReadable(descr.max) + "  ";
							s += "hits: " + ToString(pSearch->CountResults()) + "  ";
							s += pSearch->Active() ? "ACT" : "FIN"; 
						
							s += "\r\n";
							SendString(s);
						}
					}
				}
			} 
			else 
			{
				ID id = rq.GetID(ui::key_srch);
				ui::SRGroupContainer groups;
				if(!ui::GetOrderedSRGroups(id, groups, ui::SortOptions("sources", true)))
					SendString("Bad search id.\r\n");
				else
				{
					for(ui::SRGroupContainer::iterator i = groups.begin(); i != groups.end(); ++i)
					{
						std::string s = "   ";
						s += "ID: " + ToString(i->names.begin()->second) + "  ";
						s += "dn: " + i->names.begin()->first + "  ";
						s += "size: " + ui::HumanReadable(i->fileSize) + "  ";
						s += "srcs: " + ToString(i->sources);
						s += "\r\n";
						
						SendString(s);
					}
				}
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
					s += "upld: " + ui::HumanReadable(inf[i].size) + "  ";
					s += "rate: " + ToString(inf[i].avr_out/1024) + "kbps" + "  ";
				}
				s += "addr: " + IpToStr(inf[i].ip) + "  ";
				s += "nick: " + inf[i].nick;
				s += "\r\n";
				SendString(s);
			}
		}
		if(rq.Has(ui::key_hist)) {
			Statistics::UploadedFilesType hist = statisticsManager.GetStatistics().recentlyUploaded;
			SendString("History: \r\n");
			int i = 1;
			for(Statistics::UploadedFilesType::iterator it_hist = hist.begin(); it_hist != hist.end(); it_hist++, i++) {
				std::string s = "   ";
				s += ToString(i) + ". ";
				s += "name: " + it_hist->file + "  ";
				s += "upld: " + ui::HumanReadable(it_hist->bytesSent) + "  ";
				s += "addr: " + IpToStr(it_hist->ip) + "  ";
				s += "nick: " + it_hist->nick;
				s += "\r\n";
				SendString(s);
			}
		}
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
