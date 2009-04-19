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
#include "remoteui.h"
#include <fstream>
#include "webuihtml.h"
#include "remoteui.h"
#include <string>
#include <map>
#include "webtemplate.h"
#include <sstream>

class WebUIClient: public UIClient 
{
	typedef std::map <std::string, std::string> TemplateData;
	//Transmition stuff
	void HandleRequest();
	bool GetObject(const std::string& name);
	void OnDataArrived();
	bool ProcessHeader(const std::string& str_header);
	void OnDataSent();
	void SendHtml(const std::string& str, int code);
	void StartTransfer(int code);
	void DoTransfer();
	void UpdateTimeout();
	void OnFileTransfer(const std::string& name);
	
	bool keep_alive;
	std::string object_name;
	bool get_header;
	std::string content;
	int content_length;
	int fd;
	std::string text_out;
	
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
	~WebUIClient();
};

WebUIClient::~WebUIClient()
{
	if(fd >= 0) close(fd);
}

void WebUIClient::UpdateTimeout()
{
	if(keep_alive) SetTimeout(60);
}

WebUIClient::WebUIClient(): UIClient()
{
	session.Reset();
	SetTimeout(30);
	get_header = true;
	fd = -1;
}

void WebUIClient::OnDataArrived()
{
	std::string header;
	if(get_header && ReadExact(header, "\r\n\r\n")) {
		get_header = false; 
			std::cout << header << std::endl;
		if(!ProcessHeader(header)) {
			//TODO send something
			Close();
			return;
		 }
	
	}
	
	if(!get_header && content.size() < content_length && SizeIn() > 0) {
		if(SizeIn() > content_length - content.size()) {
			verb.fix << "Content overflow in webui" << verb.flush;
			Close();
			return;
		}
		
		content = ReadAll();
	}
	
	if(!get_header && content.size() == content_length) { 
		HandleRequest();
	
		get_header = true;
		content.clear();
	
		if(!keep_alive) Close();
	}
	
}
 
void WebUIClient::OnFileTransfer(const std::string& name) 
{
	if(fd >= 0) close(fd);
		
	if(object_name.find("/..") != std::string::npos) {
		SendHtml("Bad request (..)", 500);
		return;
	}
		
	fd = open(name.c_str(), O_RDONLY);
	if(fd < 0) {
		SendHtml("", 404);
	}
	else StartTransfer(200);
}

void WebUIClient::HandleRequest()
{
	//TODO: separate input into several commands
	
	if(LeftMatch(object_name, "webui/")) {
		OnFileTransfer(object_name);
	}
	else if(LeftMatch(object_name, "incoming/")) {
		OnFileTransfer(settings.general.complete_folder + object_name.substr(object_name.find("/")));
	}
	else {
		std::string cmd = content.empty() ? object_name : object_name + "?" + content;
		SendHtml(OnCommand(cmd), 200);
	}
}

void WebUIClient::StartTransfer(int code)
{
	std::string header = "HTTP/1.1 ";
	
	switch(code) {
		case 200: header += "200 OK"; break;
		case 404: header += "404 Not Found"; break;
		case 500: header += "500 Internal Server Error"; break;
		default: header += "500 Internal Server Error";
	}
	header += "\r\n";
	
	int64 content_length_out = 0;
	if(fd >= 0) {
		std::string::size_type pdot = object_name.find_last_of(".");
		if(pdot < object_name.size() - 1) {
			std::string ext = ToLower(object_name.substr(pdot + 1));
			if(ext == "png") header += "Content-Type: image/png\r\n";
			else if(ext == "tpl" || ext == "css") header += "Content-Type: text/html\r\n";
			else header += "Content-Type: application/octet-stream\r\n";
		}
		else header += "Content-Type: binary\r\n";
		content_length_out = lseek(fd, 0, SEEK_END);
		lseek(fd, 0, SEEK_SET);	
	}
	else {
		header += "Content-Type: text/html\r\n";
		content_length_out = text_out.size();
	}

	header += "Content-Length: " + itos64(content_length_out) + "\r\n";
	
	if(keep_alive) { 
		header += "Connection: Keep-Alive\r\n";
		header += "Keep-Alive: 60\r\n";
	}
	UpdateTimeout();
	header += "\r\n";
	std::cout << header << std::endl;
	std::cout << text_out << std::endl;
	SendString(header);
	if(content_length_out) DoTransfer();
}

void WebUIClient::DoTransfer() 
{
	if(fd >= 0) {
		const int BUF_SIZE = 4096;
		char buf[BUF_SIZE];
		int n = read(fd, buf, BUF_SIZE);
		
		if(n <= 0) {
			close(fd);
			fd = -1;
			if(n < 0 || !keep_alive) Close();
		}
		else {
			Send(buf, n);
		}
	}
	else if(!text_out.empty()) {
		Send(text_out);
		text_out.clear();
	}
	
}
void WebUIClient::SendHtml(const std::string& str, int code)
{
	text_out = str;
	StartTransfer(code);
}

void WebUIClient::OnDataSent()
{
	UpdateTimeout();
	DoTransfer();
	//if(session.mode == IDLE && !session.keep_alive)
	//	Close();
}

//GET /favicon.ico HTTP/1.1
//User-Agent: Opera/9.52 (X11; FreeBSD 7.1-PRERELEASE i386; U; ru)
//Host: 192.168.1.2:4080
//Accept: text/html, application/xml;q=0.9, application/xhtml+xml, image/png, image/jpeg, image/gif, image/x-xbitmap, */*;q=0.1
//Accept-Language: ru-RU,ru;q=0.9,en;q=0.8
//Accept-Charset: iso-8859-1, utf-8, utf-16, *;q=0.1
//Accept-Encoding: deflate, gzip, x-gzip, identity, *;q=0
//Referer: http://192.168.1.2:4080/
//Connection: Keep-Alive, TE
//TE: deflate, gzip, chunked, identity, trailers

bool WebUIClient::ProcessHeader(const std::string& str_header) 
{
	std::stringstream header(str_header);
	std::string line;
	
	if(!std::getline(header, line)) return false;
	if(!LeftMatch(line, "GET /") && !LeftMatch(line, "POST /")) return false;
	if(line.find(" HTTP") == std::string::npos) return false;
	int pos_start = line.find("/");
	object_name = line.substr(pos_start + 1, line.find(" HTTP") - pos_start - 1);
	
	keep_alive = false;
	content_length = 0;
	while(std::getline(header, line)) {
		line = ToLower(line);
		if(LeftMatch(line, "connection:") && line.find("keep-alive") != std::string::npos)
			keep_alive = true;
		else if(LeftMatch(line, "content-length:"))
			sscanf(line.c_str(), "content-length: %d", &content_length);
	}
	
	return true;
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

