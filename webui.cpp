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


#include "asyncsocket.h"
#include "settings.h"
#include "verbose.h"
#include "webui.h"
#include "misc.h"
#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "thread.h"
#include "buffer.h"
#include "downloader.h"
#include "uploadmanager.h"
#include "downloadmanager.h"
#include "searchmanager.h"
#include "netmanager.h"
#include "uploader.h"
#include "downloader.h"
#include "trafmanager.h"
#include "html.h"
#include "remoteui.h"
#include "link.h"
#include <fstream>
#include "webuihtml.h"
#include "remoteui.h"
#include <string>
#include <map>

extern bool shutdown;

/*const std::string TPL_INDEX = 		"webui/index.tpl";
const std::string TPL_HOME = 			"webui/home.tpl";
const std::string TPL_DOWNLOADS = 		"webui/downloads.tpl";
const std::string TPL_DOWNLOADERS = 	"webui/downloaders.tpl";
const std::string TPL_HEADER = 		"webui/header.tpl";
const std::string TPL_FOOTER = 		"webui/footer.tpl";
const std::string TPL_SEARCH_FORM = 	"webui/searchform.tpl";
const std::string TPL_SETTINGS = 		"webui/settings.tpl";
*/

class WebUIClient: public UIClient 
{
	typedef std::map <std::string, std::string> TemplateData;
	//Transmition stuff
	bool HandleRequest();
	bool GetObject(const std::string& name);
	void OnDataArrived();
	bool ProcessHeader(const std::string& str_header);
	bool HandleCommand(const ui::Command& request);
	void OnDataSent();
	void SendHtml(const std::string& str);
	void SendHtml(const Template& tpl);
	
	enum {IDLE, GET, POST};
	
	struct Session {
		time_t keep_alive;
		int content_length;
		int mode;
		std::string object_name;
		std::string get_data;
		std::string post_data;
		void Reset() 
		{
			mode = IDLE;
			content_length = 0;
			get_data.clear();
			object_name.clear();
			post_data.clear();
			keep_alive = 0;
		}
	} session;
	
public:
	WebUIClient();
};


std::string ApplySettings(const ui::Command& rq);

void WebUIClient::SendHtml(const Template& tpl)
{
	SendHtml(tpl.Get());
}

WebUIClient::WebUIClient(): UIClient()
{
	session.Reset();
	SetTimeout(30);
}

void WebUIClient::OnDataArrived()
{
	if(session.mode == IDLE) {
		std::string header;
		if(ReadExact(header, "\r\n\r\n")) {
			if(!ProcessHeader(header)) {
				Close();
				return;
			}
			
		}
	}
	
	if( (session.mode == GET) || 
		    (session.mode == POST && ReadExact(session.post_data, session.content_length)) ) {
		HandleRequest();
		session.mode = IDLE;
	}
}

void WebUIClient::SendHtml(const std::string& str)
{
	std::string header;
	header += "HTTP/1.1 200 OK\r\n";
	header += "Content-Type: text/html\r\n";
	header += "Content-Length: " + itos(str.size()) + "\r\n";
	if(session.keep_alive) { 
		header += "Connection: Keep-Alive\r\n";
		header += "Keep-Alive: " + itos(session.keep_alive - time(0)) + "\r\n";
	}
	header += "\r\n";
	Send(header);
	Send(str);
}

void WebUIClient::OnDataSent()
{
	if(session.mode == IDLE && !session.keep_alive)
		Close();
}

bool WebUIClient::ProcessHeader(const std::string& str_header)
{
	session.get_data.clear();
	session.post_data.clear();
	std::string::size_type pos = str_header.find("\r\n");
		
	std::string first_line = str_header.substr(0, pos);
	assert(session.mode == IDLE);
	if(first_line.find("GET /") == 0) session.mode = GET;
	else if (first_line.find("POST /") == 0) session.mode = POST;
	else {
		Close();
		return false;
	}
				
	std::string str_tmp = first_line.substr(first_line.find("/") + 1);
	str_tmp = str_tmp.substr(0, str_tmp.find(" HTTP"));
		
	std::string::size_type sep = str_tmp.find("?");
		
	session.object_name = str_tmp.substr(0, sep);
//std::cout << first_line << std::endl;		
//		std::cout << "req: " << buffer_in << std::endl;
//		std::cout << "obj: " << session.object_name << std::endl;
	
	if(sep != std::string::npos) {
		session.get_data = str_tmp.substr(sep + 1);
			//request.params = ExtractParams(str_tmp.substr(sep + 1));
			//std::cout << str_tmp << std::endl;
			//std::cout << "par: " << str_tmp.substr(sep + 1) << std::endl;
	}
		
	session.content_length = 0;
	do {
		pos += 2;
		
		std::string line = str_header.substr(pos, str_header.find("\r\n", pos + 1));
		if(ToLower(line) == "Connection: keep-alive") session.keep_alive = time(0) + 60;
		
		if(line.find("Content-Length:") == 0)
			sscanf(line.c_str(), "Content-Length: %d", &session.content_length);
			
		if(line.find("Keep-Alive:") == 0) {
			unsigned int t;
			sscanf(line.c_str(), "Keep-Alive: %d", &t);
			t = MIN(t, 60); //60 secs max.
			session.keep_alive = time(0) + t;
			SetTimeout(t);
		}
		pos = str_header.find("\r\n", pos + 1);
	} while (pos < str_header.size());
		
//	std::cout << session.object_name << std::endl;
//	std::cout << session.get_data << std::endl;
//	std::cout << session.post_data << std::endl;
		
	return true;
}

bool WebUIClient::GetObject(const std::string& name)
{
//	std::cout << "Get file: " << name << std::endl;
	//buffer_out.Clear();
	if(!IsFileExists(name)) {
		SendString("HTTP/1.1 404 Not found\r\n\r\n");
		verb.fix << "Can't find file: " << name << verb.flush;
		return false ;
	}
	
	int f = open(name.c_str(), O_RDONLY);
	if(f < 0) return false;
	int size = lseek(f, 0, SEEK_END);
	if(size < 0 || size > 60 * 1024) {
		close(f);
		return false;
	}
	lseek(f, 0, SEEK_SET);
	
	std::string str_reply;
	str_reply += "HTTP/1.1 200 OK\r\n";
	
	std::string::size_type pos = name.find_last_of(".");
	if(pos != std::string::npos && pos < name.size() - 1) {
		std::string ext = ToLower(name.substr(pos + 1));
		if(ext == "png") str_reply += "Content-Type: image/png\r\n";
		else if (ext == "tpl") str_reply += "Content-Type: text/html\r\n";
	}
	
	if(session.keep_alive){ 
		str_reply += "Connection: Keep-Alive\r\n";
		str_reply += "Keep-Alive: " + itos(session.keep_alive - time(0)) + "\r\n";
	}
	
	str_reply += "Content-Length: " + itos(size) + "\r\n";
	str_reply += "\r\n";
	
	SendString(str_reply);
	
	byte buf[1024];
	for(int i = 0; i < size; i += 1024) {
		int n = read(f, buf, 1024);
		Send((char*)buf, n);
	}
	close(f);
	return true;
}

bool WebUIClient::HandleRequest()
{
		//TODO: separate input into several commands
	ui::Command command;
	if(command.CommandFromString(session.object_name)) {
		std::string data = session.post_data.empty() ? session.get_data : session.post_data;
//		std::cout << data << std::endl;
		if(command.ParamsFromString(data, '&')) {
			if(HandleCommand(command))
				return true;
		}
		else {
			verb.fix << "WebUI: can't parse request" << verb.flush;
		}
	}
	
	return GetObject(session.object_name);
}

bool WebUIClient::HandleCommand(const ui::Command& request)
{
//	std::cout << "COMMAND: " << request.Command() << std::endl;
	bool status_only = false;
	
	std::string page = LoadTemplate("header").Get();
	const std::string cmd = request.GetCommand();
	if(cmd == ui::key_none) {
		SendHtml(LoadTemplate("index")); //frame page
		return true;
	}
	if(cmd == ui::key_home) page += HtmlHome();
	else if (cmd == ui::key_dl) {
		if((request.Has(ui::key_srch) && request.Has(ui::key_id)) || request.Has(ui::key_link)) {
			DownloadRequest dlrq;
			status_only = true;
			uint id = 0;
			if(request.Has(ui::key_link)) {
				if(TranslateLink(request.GetString(ui::key_link), dlrq)) {
					std::string msg = "Adding link.";
					
					msg += " Name: " + dlrq.base_name;
					
					if(!dlrq.sha1.IsEmpty()) 
						msg += " SHA1: " + dlrq.sha1.GetBase32();
					if(!dlrq.md5.IsEmpty()) 
						msg += " MD5: " + dlrq.md5.GetHex();
					if(!dlrq.ttr.IsEmpty()) 
						msg += " TTR: " + dlrq.ttr.GetBase32();
					if(!dlrq.ed2k.IsEmpty()) 
						msg += " ED2K: " + dlrq.ed2k.GetHex();
					
					msg += " Size: " + itos64(dlrq.size);
					page += msg;
					id = download_manager.CreateDownload(dlrq);
				}
				else 
					page += "Can't parse link";
			}
			else {
				SearchResult search_result;
				if(search_manager.GetUserSearchResult(request.GetUInt(ui::key_srch), request.GetUInt(ui::key_id), search_result)) {
					QueryHit hit = search_result.hit;
					dlrq.base_name = hit.dn;
					dlrq.sha1 = hit.sha1;
					dlrq.md5 = hit.md5;
					dlrq.ttr = hit.ttr;
					dlrq.ed2k = hit.ed2k;
					dlrq.bp = hit.bp;
					dlrq.size = hit.size;
					id = download_manager.CreateDownload(dlrq);
					
				}
			}
			
			if(id > 0) 
				page += "New download created. ID: " + itos(id);
			else
				page += "Can't create download";
		}
			
		if(request.Has(ui::key_stop)) {
			if(!download_manager.StopDownload(request.GetInt(ui::key_stop)))
				page += "Can't pause download: " + itos(request.GetInt(ui::key_stop));
		}
		
		if(request.Has(ui::key_resume)) {
			if(!download_manager.StartDownload(request.GetInt(ui::key_resume)))
				page += "Can't start download: " + itos(request.GetInt(ui::key_resume));
		}
		
		
		if(request.Has(ui::key_info)) {
			page += HtmlDownloadInfo(request.GetInt(ui::key_info));
		}
		
		if(request.Has(ui::key_del)) {
			if(download_manager.CancelDownload(request.GetInt(ui::key_del))) 
				page += "Download removed";
			else
				page += "Can't remove download";
		}
			
			//ShowDownloads();
			
		if(!status_only) {
			page += HtmlDownloads();
			//page += LoadTemplate("downloads").Get();
			//page += LoadTemplate("downloaders").Get();
			//page += HtmlRecentlyDownloaded();
		}
	}
		
	else if (cmd == ui::key_upl) page += HtmlUploads();
	else if (cmd == ui::key_log) page += HtmlVerboseHistory();
	else if (cmd == ui::key_srch) {
		if(request.Has(ui::key_show)) 
			page += HtmlSearchResults(request.GetInt(ui::key_show));
		else if(request.Has(ui::key_dn)) {
			SearchDescriptor descr;
			
			std::set<std::string> keywords;
			ExtractKeywords(ToLower(request.GetString(ui::key_dn)), keywords);

			for(std::set<std::string>::iterator j = keywords.begin(); j != keywords.end(); j++)
				descr.dn += *j + " ";

			if (request.Has(ui::key_min)) 
				descr.min = GetSizeValue(ToLower(request.GetString(ui::key_min)).c_str());
			if (request.Has(ui::key_max)) 
				descr.max = GetSizeValue(ToLower(request.GetString(ui::key_max)).c_str());

			if (descr.min > 0 && descr.max == 0) descr.max = INFINITY;
			
			if(descr.dn.size() >= 3 && descr.min >= 0 && descr.max >= 0) {	
				page += "Created search. ID: " + 
						itos(search_manager.Create(descr));
			}
			else 
				page += "Can't create search"; 
		} 
		else if(request.Has(ui::key_del)) {
			int id = request.GetInt(ui::key_del);
			GUID guid;
			if(search_manager.Remove(id))
				page += "Search " + itos(id) + " deleted.";
			else
				page += "Can't remove search " + itos(id);
	
		}	
		else if(request.Has(ui::key_stop)) {
			int id = request.GetInt(ui::key_stop);
			GUID guid;
			if(search_manager.Stop(id))
				page += "Search " + itos(id) + " stopped.";
			else
				page += "Can't stop search " + itos(id);
	
		}
		
		else if(request.Has(ui::key_resume)) {
			int id = request.GetInt(ui::key_resume);
			GUID guid;
			if(search_manager.Resume(id))
				page += "Search " + itos(id) + " resumed.";
			else
				page += "Can't resume search " + itos(id);
	
		}
		else page += LoadTemplate("searchform").Get();
			
		page += HtmlSearches();			
	}
		
	else if(cmd == ui::key_settings) {
		if(request.IsEmpty()) page += HtmlSettings();
		else page += ApplySettings(request);
	}
	else if(cmd == ui::key_kill) shutdown = true;
	
	else return false;
	
	page += LoadTemplate("footer").Get();
	
	SendHtml(page);
	
	return true;
	
}

std::string ApplySettings(const ui::Command& rq)
{
	//cloning settings
	Settings st = settings;
	
	std::string out;
	
	//adding what we can from request
	std::map <std::string, std::string>::const_iterator i;
	for(i = rq.parameters.begin(); i != rq.parameters.end(); i++) {
		try {
			st.Set(i->first, DecodeURL(i->second));
		}
		catch (opt::error) {
			out += "Bad value: " + i->second + "<br>";
		}
	}
	
	st.Save(config_file);
	
	out += "Settings saved";
	
	//applying some settings
	settings.general.user_name = st.general.user_name;
	settings.net.max_hubs = st.net.max_hubs;
	settings.net.max_bw_in = st.net.max_bw_in;
	settings.net.max_bw_out = st.net.max_bw_out;
	settings.net.max_uploads = st.net.max_uploads;
	settings.net.max_downloads = st.net.max_downloads;
	settings.net.queue_size = st.net.queue_size;
	settings.net.uploads_per_host = st.net.uploads_per_host;
	settings.net.remote_ui_ranges = st.net.remote_ui_ranges;
	settings.lib.hash_rate = st.lib.hash_rate;
	
	return out;
}

bool WebUI::Start(int port) 
{
	Template::SetRootDir("webui");
//	LoadTemplates();
	return UIServer::Start(port);
}

UIClient* WebUI::CreateClient()
{
	return new WebUIClient;
}

