#ifndef REMOTEUI_H
#define REMOTEUI_H

#include <vector>
#include <time.h>
#include <map>
#include "searchmanager.h"
#include "downloadmanager.h"
#include "uploadmanager.h"
#include "trafmanager.h"
#include "netmanager.h"
#include "settings.h"
#include "verbose.h"

typedef std::map <uint, std::pair<srch::Criteria, srch::Status> > SearchesInfo;

namespace ui
{
	class Client: public AsyncSocket {
		friend class Server;
		Buffer buffer_in;
		Buffer buffer_out;
		time_t timestamp;
		time_t timeout;
		Mutex mx;

	protected:
		virtual void OnDataArrived() {};
		virtual void OnReceive();
		virtual void OnStalled();
		virtual void Tic();
		virtual void OnSend();
		virtual void OnDataSent() {};
	
	public:
		void SetTimeout(time_t t);
		uint SizeIn();
		bool ReadExact(std::string& str, std::string sep);
		bool ReadExact(std::string& str, uint len);
		std::string ReadAll();
		Client();
		void Send(const char* buf, int len);
		void Send(const std::string& str);
		virtual ~Client() 
		{ 
			if(!IsClosed()) 
				Close(); 
		}
	
	};

	class Server: protected AsyncSocket {
		typedef std::vector<Client*> ClientsType;
		ClientsType clients;
		Mutex mx_clients;
	
	protected:
		virtual Client* CreateClient() = 0;
		virtual void OnClientConnected(Client*) {};
	
	public:
		void AttachClient(Client* p);
		virtual bool Start(int port);
		virtual void Tic();
		virtual void OnAccept(int skt);
		virtual ~Server() { Close(); }
	};

	class Command {
	public:
		Command(): command("") {}
		//void Show() const;
		bool FromString(const std::string& str, char sep = ' ');
		bool CommandFromString(const std::string& str);
		bool ParamsFromString(const std::string& str, char sep);
		bool Has(const std::string& param) const;
		bool IsFlag(const std::string& param) const;
		void Clear();
		bool IsEmpty() const;
		std::string GetCommand() const;
		std::string GetString(const std::string& param) const;
		int GetInt(const std::string& param) const;
		uint GetUInt(const std::string& param) const;
		ID GetID(const std::string& param) const;
		int64 GetInt64(const std::string& param) const;
		
		std::string command;
		std::map <std::string, std::string> parameters;
	};
	
	const std::string key_get = 		"get";
	const std::string key_set = 		"set";
	const std::string key_del = 		"del";
	const std::string key_min = 		"min";
	const std::string key_max = 		"max";
	const std::string key_main = 		"main";
	const std::string key_quit = 		"quit";
	const std::string key_kill = 		"kill";
	const std::string key_link = 		"link";
	const std::string key_list = 		"list";
	const std::string key_show = 		"show";
	const std::string key_stop = 		"stop";
	const std::string key_hist = 		"hist";
	const std::string key_dn = 		"dn";
	const std::string key_id = 		"id";
	const std::string key_srch = 		"srch";
	const std::string key_dl = 		"dl";
	const std::string key_upl = 		"upl";
	const std::string key_neighb = 		"neighb";
	const std::string key_verb = 		"verb";
	const std::string key_update = 		"update";
	const std::string key_bw = 		"bw";
	const std::string key_option = 		"option";
	const std::string key_search = 		"search";
	const std::string key_net = 		"net";
	const std::string key_info = 		"info";
	const std::string key_resume = 		"resume";
	const std::string key_incoming = 	"incoming";
	const std::string key_home = 		"home";
	const std::string key_settings = 	"settings";
	const std::string key_statistics = 	"statistics";
	const std::string key_log = 		"log";
	const std::string key_none = 		"";
	const std::string key_expand = 		"expand";
	const std::string key_sort = 		"sort";
	const std::string key_sortby = 		"sortby";
	const std::string key_order = 		"order";
	const std::string key_extensions = 	"extensions";
	const std::string key_media = 		"media";
	const std::string key_priority = 	"priority";


	struct bad_command{};
}

extern Settings settings;
extern Verbose verbose;
extern DownloadManager download_manager;
extern UploadManager upload_manager;
extern SearchManager search_manager;
extern NetManager net_manager;
extern TrafManager traf_manager;

#endif //REMOTEUI_H
