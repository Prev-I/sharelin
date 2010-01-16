/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <wieldar@gmail.com>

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

#include "webuiclient.hpp"
#include "webuiserver.hpp"
#include <boost/algorithm/string.hpp>
#include <iostream>
#include "settings.hpp"
#include <ui/command.hpp>
#include "verbose.hpp"
#include "uiport.hpp"
#include "uimanager.hpp"
#include "ui/template.hpp"

extern Settings settings;
extern Verbose verb;

WebUIClient::WebUIClient(ba::io_service& io, WebUIServer& server, UIPort& uiport):
	socket_(io), server_(server), uiport_(uiport), request_(REQUEST_SIZE), uploader_(socket_)
{
}

void WebUIClient::Start()
{
	ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
}

void WebUIClient::OnHeader(const bs::error_code& err)
{
	std::cout << "Reading headers" << std::endl;
	if(!err)
	{
		uint contentLength = 0;
		std::istream r(&request_);
		std::string reqType, reqProto;
		if(r >> reqType >> object_ >> reqProto)
		{
			std::string line;
			while(getline(r, line))
			{
				std::stringstream s(line);
				std::string field;
				s >> field;
				if(boost::iequals(field, "Connection:"))
				{
					boost::to_lower(line);
					keepAlive_ = line.find("keep-alive") != std::string::npos;
				}
				if(boost::iequals(field, "content-length:"))
					s >> contentLength;
			}

			if(contentLength > REQUEST_SIZE) DetachMe();
			else if(contentLength > 0)
				ba::async_read(socket_, request_, ba::transfer_at_least(contentLength), 
						boost::bind(&WebUIClient::OnContent, this, ba::placeholders::error));
			else OnRequest();
		}
		else DetachMe();
	}
	else 
	{
		std::cout << err.message() << std::endl;
		DetachMe();
	}
}

void WebUIClient::DetachMe()
{
	server_.Detach(shared_from_this());
}

void WebUIClient::OnContent(const bs::error_code& err)
{
	if(!err)
	{
		std::istream r(&request_);
		std::string line;
		getline(r, line);
		object_.push_back(object_.find("?") == std::string::npos ? '?' : '&' );
		object_ += line;
		OnRequest();
	}
	else DetachMe();
}

void WebUIClient::OnRequest()
{
	verb.adv << "WebUI request: " << object_ << verb.flush;

	try
	{
		/*
		if(boost::starts_with(object_, "/img"))
			ServeFile();
		else
		*/	HandleCommand();
		uploader_.Send(10, boost::bind(&WebUIClient::OnContent, this, ba::placeholders::error));

	}
	catch(UI::Command::Error& err)
	{
		verb.bas << "WebUI: " << err.what() << verb.flush;
	}
}
/*
void WebUIClient::ServeFile()
{
	if(!object.empty())
		object_.erase(0, 1);

	std::ostream r(&response_);
	r << "HTTP/1.1 200 OK\r\n";

	r << "Content-Type: text/html\r\n";
	r << "Content-Length: " << content_.size() << "\r\n";
	r << "\r\n";

	if(object_.find("..") == std::string::npos)
		r << "404 Not Found\r\n";
	else
	{
		FilePtr pFile = FilePtr(new std::fstream(object_.c_str(), std::ios::binary | std::ios::in));
		if(pFile->good())
		{

			
			r << "500 Internal Server Error\r\n";


	if(keepAlive_) 
		r << "Keep-Alive: 60\r\n";

	ba::async_write(socket_, response_, boost::bind(&WebUIClient::PageHeaderSent, this, ba::placeholders::error));
}
*/
void WebUIClient::HandleCommand()
{
	using namespace UI;

	if(!object_.empty())
		object_.erase(0, 1);

	if(object_.empty()) 
		object_ = StaticName::ToString(Tag::home);

	UI::Command cmd;
	
	std::string::size_type cmdSepPos = object_.find('?');
	if(cmdSepPos == std::string::npos)
		cmd.FromString(object_);
	else
		cmd.FromString(object_.substr(0, cmdSepPos), object_.substr(cmdSepPos + 1));

	const std::string root = settings.general.appHome + "/webui/default";

	UIManager ui(uiport_, root);
	std::string result;
	ui.Do(cmd, result);
	std::cout << result << std::endl;
	content_.clear();
	content_.reserve(result.size());
	std::copy(result.begin(), result.end(), std::back_inserter(content_));

	std::ostream r(&response_);
	r << "HTTP/1.1 200 OK\r\n";
	r << "Content-Type: text/html\r\n";
	r << "Content-Length: " << content_.size() << "\r\n";
	if(keepAlive_) 
		r << "Keep-Alive: 60\r\n";
	r << "\r\n";

	ba::async_write(socket_, response_, boost::bind(&WebUIClient::PageHeaderSent, this, ba::placeholders::error));
}

void WebUIClient::PageHeaderSent(const bs::error_code& err)
{
	if(!err)
	{
		if(content_.empty())
			ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
		else
			ba::async_write(socket_, ba::buffer(content_), boost::bind(&WebUIClient::TransferComplete, this, ba::placeholders::error));
	}
	else
		server_.Detach(shared_from_this());
}


void WebUIClient::TransferComplete(const bs::error_code& err)
{
	//TODO keepAlive
	if(!err)
		ba::async_read_until(socket_, request_, "\r\n\r\n", boost::bind(&WebUIClient::OnHeader, this, ba::placeholders::error));
	else
		server_.Detach(shared_from_this());
}

