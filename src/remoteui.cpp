#include "link.h"
#include "remoteui.h"
#include <cstring>
#include "misc.h"
#include "verbose.h"

using namespace ui;

bool Server::Start(int port) 
{
	if(!Bind(port)) {
		verb.bas << "Can't bind to port: " << ToString(port) << verb.flush;
		return false;
	}
	
	if(!Listen(4)) {
		verb.bas << "Listen failed" << verb.flush;
		return false;
	}
	
	return true;
}

void Client::OnStalled()
{
	Close();
}

void Client::OnReceive()
{
	char buf[1024];
	int n = Receive(buf, 1024);
	if(n > 0) { 
		buffer_in.Put((byte*)buf, n);
		OnDataArrived();
	}
		
	if(buffer_in.Size() >= 60*1024 || n < 1) 
		Close();
}

void Client::Tic()
{
	if(timeout && timeout + timestamp < time(0)) 
		OnStalled();
}

void Client::SetTimeout(time_t t)
{
	timeout = t;
	timestamp = time(0);
}

Client::Client()
{
	timeout = 0;
	timestamp = time(0);
}

void Server::AttachClient(Client* p)
{
	
	MLock lock(mx_clients);
	clients.push_back(p);
}

void Server::OnAccept(int skt)
{
	MLock lock(mx_clients);
	Client* p = CreateClient();
	p->Accept(skt);
	if(IsRemoteUIAllowed(p->GetHostIp())) 
	{
		clients.push_back(p);
		OnClientConnected(p);
	}
	else 
	{
		p->SendString("Your IP not allowed\r\n\r\n");
		p->Close();
		delete p;
	}
}

void Server::Tic()
{
	mx_clients.Lock();
	ClientsType tmpClients = clients;
	mx_clients.Unlock();
	for(ClientsType::iterator i = tmpClients.begin(); i != tmpClients.end(); ++i)
		(*i)->Tic();

	MLock lock(mx_clients);
	for(ClientsType::iterator i = clients.begin(); i != clients.end();) {
		if((*i)->IsClosed()) 
		{
			delete *i;
			i = clients.erase(i);
		}
		else 
			++i;
	}
}

void Command::Clear()
{
	parameters.clear();
	command = key_none;
}

bool Command::IsFlag(const std::string& param) const
{
	std::map<std::string, std::string>::const_iterator i = parameters.find(ToLower(param));
	if(i == parameters.end()) throw bad_command();
	return i->second.empty();
}

bool Command::Has(const std::string& param) const
{
	return parameters.find(ToLower(param)) != parameters.end();
}

int Command::GetInt(const std::string& param) const
{
	std::map<std::string, std::string>::const_iterator i = parameters.find(ToLower(param));
	if(i == parameters.end()) throw bad_command();
	
	int x;
	if(sscanf(i->second.c_str(), "%d", &x) == 1) return x;
	throw bad_command();
}

uint Command::GetUInt(const std::string& param) const
{
	return GetInt(param);
}

ID Command::GetID(const std::string& param) const
{
	return GetUInt(param);
}

int64 Command::GetInt64(const std::string& param) const
{
	std::map<std::string, std::string>::const_iterator i = parameters.find(ToLower(param));
	if(i == parameters.end()) throw bad_command();
	
	int64 x;
	if(sscanf(i->second.c_str(), "%lld", &x) == 1) return x;
	throw bad_command();
}

std::string Command::GetString(const std::string& param) const
{
	std::map<std::string, std::string>::const_iterator i = parameters.find(ToLower(param));
	if(i == parameters.end()) throw bad_command();
	
	return i->second;
}

inline std::string ReadStringItem(const char*& p, char sep) 
{
	while(*p == sep) p++; //Skip spaces
	bool subtext = *p == '"';
	
	if(subtext) p++;
	
	std::string s;
	
	//while not end of string and *p != separator 
	while(*p) {
		if(*p == '\\' && *(p + 1)) //if backslash, use the symbol after it
			s += *(++p);
		else
			s += *p;
		
		p++;
		
		if(*p == 0) break;
		
		if(subtext && *p == '"') {
			p++;
			break;
		}
		
		if(!subtext && (*p == sep || *p == '='))
			break;
	}
	
	while(*p == sep) p++; //Skip spaces
	
	return s;
}

uint Client::SizeIn()
{
	return buffer_in.Size();
}

bool Client::ReadExact(std::string& str, std::string sep)
{
	std::string s((const char*)buffer_in.Get(), buffer_in.Size());
	std::string::size_type pos = s.find(sep);
	if(pos != std::string::npos) {
		str = s.substr(0, pos);
		buffer_in.Pop(pos + sep.size());
		return true;
	}
	return false;
}

bool Client::ReadExact(std::string& str, uint len)
{
	if(buffer_in.Size() < len) return false;
	str = std::string((const char*)buffer_in.Get(), len);
	buffer_in.Pop(len);
	return true;
	
}

std::string Client::ReadAll()
{
	std::string s((const char*)buffer_in.Get(), buffer_in.Size());
	buffer_in.Clear();
	return s;
}

bool Command::FromString(const std::string& str, char sep)
{
	std::string::size_type pos = str.find(sep);
	
	if(!CommandFromString(str.substr(0, pos)))
		return false;
	
	if(pos < str.size() - 1) {
		if(!ParamsFromString(str.substr(pos + 1), sep))
			return false;
	}
	
	return true;
}

bool Command::CommandFromString(const std::string& str)
{
	command = ToLower(str);
	return true;
	
/*	if(str.size() > 8) return false;
	
	if(str.empty()) command = ui::NONE;
	else command = STRING_TO_NAME(ToUpper(str));
	 
	return true;*/
}

bool Command::ParamsFromString(const std::string& str, char sep)
{
	parameters.clear();
	
	const char* p = str.c_str();
	
	while(*p) {
		std::string str_param = ReadStringItem(p, sep);
		if(str_param.empty())
			return false;
		
		std::string val;
		if(*p == '=') {
			p++;
			if(*p != sep)
				val = ReadStringItem(p, sep);
			else 
				p++;
		}
		
		parameters[ToLower(str_param)] = val;
	}
	
	return true;
}

std::string Command::GetCommand() const
{
	return command;
}

/*void ui::Command::Show() const
{
	//std::cout << "REQUEST: " << command << std::endl;
	//std::map<std::string, std::string>::const_iterator it;
	//for(it = parameters.begin(); it != parameters.end(); it++) 
	//	std::cout << "   " << it->first << " => " << it->second << std::endl;
	
}*/

bool Command::IsEmpty() const
{
	return parameters.empty();
}


/*int UIController::CreateSearch(const ui::Command& rq)
{
	if(rq.Has(ui::key_dn) && rq.GetString(ui::key_dn).size() < 3) return -1;
	
	srch::Criteria descr;
	
	if(rq.Has(ui::key_min)) {
		descr.min = rq.GetInt64(ui::key_min);
		descr.max = INFINITY;
	}
	
	descr.dn = rq.GetString(ui::key_dn);
	
	if(rq.Has(ui::key_max)) descr.max = rq.GetInt64(ui::key_max);
	
	return search_manager.Create(descr);
}*/

/*void UIController::GetSearches(SearchesInfo& inf)
//void Sharelin::GetSearches(std::vector<SearchInfo>& inf_vec)
{
	SearchManager::IDList ids = search_manager.GetIDs();
	for(SearchManager::IDList::iterator i = ids.begin(); i != ids.end(); i++) {
		srch::Criteria descr;
		SearchStatus stat;
		search_manager.GetUserSearch(*i, &descr, &stat, 0);
		inf[*i] = std::pair<SearchDescriptor, SearchStatus>(descr, stat);
	}

}*/

/*uint UIController::CreateDownload(uint sid, uint rid)
{
	if(sid < 1) return false;
	
	SearchResult result;
	if(!search_manager.GetUserSearchResult(sid, rid, result)) return false;
	
	DownloadRequest rq;
	QueryHit hit = result.hit;
	rq.base_name = hit.dn;
	rq.sha1 = hit.sha1;
	rq.md5 = hit.md5;
	rq.ttr = hit.ttr;
	rq.ed2k = hit.ed2k;
	rq.bp = hit.bp;
	rq.size = hit.size;
	
	return download_manager.CreateDownload(rq);
}*/

void Client::Send(const char* buf, int len)
{
	MLock lock(mx);
	buffer_out.Put((const byte*) buf, len);
	ModifyPollFlags(POLLOUT);	
}

void Client::Send(const std::string& str)
{
	Send(str.c_str(), str.size());
}

void Client::OnSend()
{
	mx.Lock();
	int len = MIN(buffer_out.Size(), 1024);
	byte buf[1024];
	buffer_out.Pop(buf, len);
	AsyncSocket::Send(buf, len);
	if(buffer_out.Empty()) 
	{
		ModifyPollFlags(0, POLLOUT);
		mx.Unlock();
		OnDataSent();
	}
	else mx.Unlock();
	
}
/*uint UIClient::CreateDownload(const Link& link)
{
	return download_manager.CreateDownload(link);
}
*/
