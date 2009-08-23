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

#include "webuihtml.h"
#include "settings.h"
#include "misc.h"
#include "netmanager.h"
#include "download.h"
#include "downloadmanager.h"
#include "uploadmanager.h"
#include "searchmanager.h"
#include "trafmanager.h"
#include <map>
#include <fstream>
#include "verbose.h"
#include "webtemplate.h"
#include "link.h"
#include "sharemanager.h"
#include <iterator>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "identity.hpp"
#include "uicommons.h"
#include <stdexcept>
#include "statistics.h"
#include "thread.h"
#include "url.h"
#include "updateswatch.h"
#include <boost/algorithm/string.hpp>
#include "remoteui.h"

extern Settings settings;
extern Verbose verbose;
extern NetManager net_manager;
extern DownloadManager download_manager;
extern UploadManager upload_manager;
extern SearchManager search_manager;
extern TrafManager traf_manager;
extern bool globalShutdown;
extern ShareManager share_manager;
extern StatisticsManager statisticsManager;
extern UpdatesWatch updatesWatcher;

namespace wui
{
	const std::string activeDownloads = "adl";
	const std::string oldDownloads = "odl";
	const std::string sharedFiles = "sfl";
	const std::string incomingFiles = "ifl";
	const std::string searchResults = "sres";
	const std::string showDownloaders = "expdlr";
}

namespace media
{
	const std::string video = "avi mp4 mpeg mpg ogm";
	const std::string audio = "mp3 wav mid ogg";
	const std::string archive = "rar zip 7z cab";
	const std::string virus = "exe com";
	const std::string iso = "iso nrg bin";
	const std::string document = "pdf doc txt chm docx odt rtf";
	const std::string picture = "bmp psd gif png jpg jpeg xcf";
	const std::string::size_type npos = std::string::npos;
}

template <class C> class Preferences
{
public:
	C Get(const std::string& key) const
	{
		MLock lock(mx_);
		C result;
		typename std::map<std::string, C>::const_iterator i = prefs_.find(ToLower(key));
		if(i != prefs_.end())
			result = i->second;
		return result;
	}

	void Set(const std::string& key, const C& val)
	{
		MLock lock(mx_);
		prefs_[ToLower(key)] = val;
	}

private:
	mutable Mutex mx_;
	std::map<std::string, C> prefs_;
};

static Preferences<ui::SortOptions> prefSort;
static Preferences<std::string> prefGeneral;

std::string HtmlHome();
std::string HtmlShare();
std::string HtmlDownloads();
std::string HtmlDownloadInfo(ID id);
std::string HtmlUploads();
std::string HtmlSearches();
std::string HtmlSearchResults(ID id);
std::string HtmlLog();
std::string HtmlIncoming();
std::string HtmlSettings();
std::string GetTemplate(const std::string& name);
std::string ApplySettings(const ui::Command& rq);
std::string FileType(const std::string& name);
std::string FormatPage(const std::string& content = "", const std::string& menu_item = "", const std::string& body = ""); 
std::string FormatPage(const Template& tpl, const std::string& menu_item = "", const std::string& body = ""); 
std::string FormatStatus(const std::string& text);
void OnSelectedDownloads(const ui::Command& cmd);

void InitDefaults()
{
	prefSort.Set(wui::activeDownloads, ui::SortOptions("name", true));
	prefSort.Set(wui::sharedFiles, ui::SortOptions("name", true));
	prefSort.Set(wui::searchResults, ui::SortOptions("sources", false));
	prefSort.Set(wui::incomingFiles, ui::SortOptions("name", true));
	prefGeneral.Set(wui::showDownloaders, "no");

}

std::string FormatPage(const std::string& content, const std::string& menu_item, const std::string& body)
{
	Template tpl_page("page.tpl");
	
	tpl_page.Add("hl", menu_item);
	tpl_page.Add("content", content);
	tpl_page.Add("body", body);
	return tpl_page.Get();	
}

std::string FormatStatus(const std::string& text) {
	Template tpl("status.tpl");
	tpl.Add("text", text);
	return tpl.Get();
}

std::string FormatPage(const Template& tpl, const std::string& menu_item, const std::string& body)
{
	return FormatPage(tpl.Get(), menu_item, body);
}

std::string AdaptString(std::string s)
{
	const uint max = 80;
	//we want to ensure that there's a possibility (a space) in the line in every max sequence
	
	uint count = 0;
	uint not_alnum = 0;
	for(uint i = 0; i < s.size(); i++) {
		if(s[i] == ' ') count = 0;
		else count++;
		if(!isalnum(s[i])) not_alnum = i;
		
		if(count == max) {
			//let's add a space
			if(i - not_alnum >= max - 1 || not_alnum == 0) //not alnum is too far
				not_alnum = i;
			count = i - not_alnum;
			if(not_alnum + 1 == s.size()) break;
			s.insert(not_alnum + 1, " "); 
			not_alnum = 0;
		
		}
	}
	
	return s;
}

std::string GetTemplate(const std::string& name)
{
	Template tpl(name);
	return tpl.Get();
}


std::string FileType(const std::string& name)
{
	std::string::size_type pos = name.find_last_of(".");
	if(pos >= name.size() - 1) return "unknown";
	
	std::string ext = ToLower(name.substr(pos + 1));
	if(ext == "tmp") return "tmp";
	else if(media::video.find(ext) != media::npos)
		return "video";
	else if(media::audio.find(ext) != media::npos)
		return "audio";
	else if(media::archive.find(ext) != media::npos)
		return "archive";
	else if(media::virus.find(ext) != media::npos)
		return "virus"; //most likely =)
	else if(media::iso.find(ext) != media::npos)
		return "iso";
	else if(media::document.find(ext) != media::npos)
		return "doc";
	else if(media::picture.find(ext) != media::npos)
		return "picture";
	else 
		return "unknown";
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
	settings.net.max_files = st.net.max_files;
	settings.net.queue_size = st.net.queue_size;
	settings.net.uploads_per_host = st.net.uploads_per_host;
	settings.net.remote_ui_ranges = st.net.remote_ui_ranges;
	settings.lib.hash_rate = st.lib.hash_rate;
	settings.webui.style = st.webui.style;
	UpdateStyle();
	download_manager.OnSettingsUpdated();
	
	return FormatStatus(out);
}

void UpdateStyle()
{
	std::string style = settings.webui.style.empty() ? "default" : settings.webui.style;
	Template::SetRootDir("webui/" + style);
}

void OnSelectedDownloads(const ui::Command& cmd)
{
	enum SCom {UNKNOWN, REMOVE, PAUSE, RESUME, PLOW, PBELOW, PNORMAL, PABOVE, PHIGH} scom;
	scom = UNKNOWN;
	
	const std::string selstr = cmd.GetString("selected");
	if(selstr == "remove")
		scom = REMOVE;
	else if(selstr == "pause")
		scom = PAUSE;
	else if(selstr == "resume")
		scom = RESUME;
	else if(selstr == "priorityl")
		scom = PLOW;
	else if(selstr == "priorityb")
		scom = PBELOW;
	else if(selstr == "priorityn")
		scom = PNORMAL;
	else if(selstr == "prioritya")
		scom = PABOVE;
	else if(selstr == "priorityh")
		scom = PHIGH;

	if(scom == UNKNOWN)
		return;

	typedef std::vector<ID> IDVec;
	IDVec ids;
	download_manager.DumpIDs(std::back_inserter(ids));

	for(IDVec::iterator i = ids.begin(); i != ids.end(); ++i)
	{
		const ID id = *i;
		std::string selid("sel");
		selid.append(ToString(id));
		if(!cmd.Has(selid))
			continue;

		switch (scom)
		{
			case REMOVE: download_manager.Cancel(id); break;
			case RESUME: download_manager.Resume(id); break;
			case PAUSE: download_manager.Pause(id); break;
			case PLOW: download_manager.SetPriority(id, 0); break;
			case PBELOW: download_manager.SetPriority(id, 1); break;
			case PNORMAL: download_manager.SetPriority(id, 2); break;
			case PABOVE: download_manager.SetPriority(id, 3); break;
			case PHIGH: download_manager.SetPriority(id, 4); break;
			default: continue;
		}
	}
}

std::string OnCommand(const std::string& scommand)
{
	//if(scommand.empty()) return GetTemplate("index.tpl"); //frame page
	
	ui::Command request;
	
	if(scommand.find("?") != std::string::npos) {
		request.CommandFromString(scommand.substr(0, scommand.find("?")));
		request.ParamsFromString(scommand.substr(scommand.find("?") + 1), '&');
	}
	else request.CommandFromString(scommand);
	//if(!request.FromString(scommand, '&')) return "error parsing";
//	std::cout << "COMMAND: " << request.Command() << std::endl;
	bool status_only = false;
	
	const std::string cmd = request.GetCommand();

	if(request.Has(ui::key_sort) && request.Has(ui::key_sortby))
	{
		const std::string keySort = request.GetString(ui::key_sort);
		const std::string keySortby = request.GetString(ui::key_sortby);
		ui::SortOptions sopt = prefSort.Get(keySort);

		if(sopt.sortby == request.GetString(ui::key_sortby))
			sopt.forward = !sopt.forward;
		sopt.sortby = keySortby;
		prefSort.Set(keySort, sopt);
	}

	if(cmd == ui::key_home || scommand.empty()) 
		return FormatPage(HtmlHome(), "home");
	else if (cmd == ui::key_dl) 
	{
		if(request.Has(ui::key_srch) && request.Has(ui::key_id) || request.Has(ui::key_link)) 
		{
			status_only = true;
			ID id = 0;
			try
			{
				if(request.Has(ui::key_link))
					id = ui::DownloadWithLink(request.GetString(ui::key_link));
				else
					id = ui::DownloadWithSearch(request.GetUInt(ui::key_srch), request.GetUInt(ui::key_id));
			}
			catch(std::runtime_error& err)
			{
				return FormatStatus("Can't create download. Reason: " + std::string(err.what()));
			}

			return FormatStatus("New download created. ID: " + ToString(id));
		}
			
		if(request.Has(ui::key_priority) && request.Has(ui::key_id))
			download_manager.SetPriority(request.GetID(ui::key_id), request.GetUInt(ui::key_priority));

		if(request.Has(ui::key_stop)) 
			if(!download_manager.Pause(request.GetInt(ui::key_stop)))
				return FormatStatus("Can't pause download: " + ToString(request.GetInt(ui::key_stop)));
		
		if(request.Has(ui::key_resume)) 
			if(!download_manager.Resume(request.GetInt(ui::key_resume)))
				return FormatStatus("Can't start download: " + ToString(request.GetInt(ui::key_resume)));
		
		if(request.Has(ui::key_info)) 
			return FormatPage(HtmlDownloadInfo(request.GetInt(ui::key_info)) + "<br>" + HtmlDownloads(), "downloads");
		
		if(request.Has(ui::key_del)) 
			if(!download_manager.Cancel(request.GetInt(ui::key_del))) 
				return FormatStatus("Can't remove download");
			
		if(request.Has("selected"))
			OnSelectedDownloads(request);

		if(!status_only) 
		{
			if(request.Has(ui::key_expand))
				prefGeneral.Set(wui::showDownloaders, request.GetString(ui::key_expand));

			return FormatPage(HtmlDownloads(), "downloads");
		}
	}
		
	else if (cmd == ui::key_upl) return FormatPage(HtmlUploads(), "uploads");
	else if (cmd == ui::key_log) return FormatPage(HtmlLog(), "log");
	else if (cmd == ui::key_incoming) {
		if(request.Has(ui::key_del)) { 
			unlink(DecodeURL(settings.general.complete_folder + "/" + request.GetString(ui::key_del)).c_str());
			statisticsManager.EraseDownloaded(request.GetString(ui::key_del));
		}
		
		return FormatPage(HtmlIncoming(), "incoming");
	}
	else if ( cmd == "share" ) 
		return FormatPage( HtmlShare(), "share" );
	else if (cmd == ui::key_srch) 
	{
		std::string html;
		if(request.Has(ui::key_show)) 
			return FormatPage( HtmlSearchResults(request.GetInt(ui::key_show)) );
		else if(request.Has(ui::key_dn)) 
		{
			srch::Criteria descr;
			
			descr.dn = ToLower(DecodeURL(request.GetString(ui::key_dn)));
			
			if(request.Has(ui::key_media))
			{
				std::string extensions;
				const std::string key_media = ToLower(request.GetString(ui::key_media));
				if(key_media == "video")
					extensions = media::video;
				else if(key_media == "audio")
					extensions = media::audio;
				else if(key_media == "picture")
					extensions = media::picture;
				else if(key_media == "document")
					extensions = media::document;
				else if(key_media == "store")
					extensions = media::archive + " " + media::iso;
				else if(key_media == "virus")
					extensions = media::virus;

				std::stringstream streamext(extensions);
				std::string ext;
				while(streamext >> ext)
					descr.extensions.insert(ext);
			}
			if(request.Has(ui::key_extensions))
			{
				std::stringstream streamext(request.GetString(ui::key_extensions));
				std::string ext;
				while(streamext >> ext)
					descr.extensions.insert(ToLower(ext));
			}
			if (request.Has(ui::key_min)) 
				descr.min = ui::GetSizeValue(ToLower(request.GetString(ui::key_min)).c_str());
			if (request.Has(ui::key_max)) 
				descr.max = ui::GetSizeValue(ToLower(request.GetString(ui::key_max)).c_str());

			if (descr.min > 0 && descr.max == 0) descr.max = INFINITY;
			
			if(descr.dn.size() >= 3 && descr.min >= 0 && descr.max >= 0)
			{
				Search::Ptr p = search_manager.Create(descr, Search::USER);
				p->SetEndless(request.Has("endless"));
			}
			else 
				return FormatStatus("Can't create search"); 
		} 
		else if(request.Has(ui::key_del))
		{	
			if(!search_manager.Remove(request.GetID(ui::key_del)))
				return FormatStatus("Can't remove search. Bad id.");
		}
		else if(request.Has(ui::key_stop)) 
		{
			if(!search_manager.Stop(request.GetID(ui::key_stop)))
				return FormatStatus("Can't stop search. Bad id.");
		}	
		else if(request.Has(ui::key_resume)) 
		{
			if(!search_manager.Resume(request.GetID(ui::key_resume)))
				return FormatStatus("Can't resume search. Bad id.");
		}	
		return FormatPage(html + HtmlSearches(), "search", "onload = \"document.search.dn.focus()\"");	
	}
		
	else if(cmd == ui::key_settings) {
		if(request.IsEmpty()) return FormatPage(HtmlSettings(), "settings");
		else return ApplySettings(request);
	}
	else if(cmd == ui::key_kill) globalShutdown = true;
	
	else return FormatStatus("Unknown command");
	
	return "";
}

std::string HtmlIncoming()
{
	Template tpl("incoming.tpl");
	
	ui::IncomingFilesType files = ui::GetOrderedIncomingFiles(prefSort.Get(wui::incomingFiles));
	
	for(ui::IncomingFilesType::iterator i = files.begin(); i != files.end(); ++i) 
	{
		tpl.Add("name", i->name);
		tpl.Add("size", ui::HumanReadable(i->size));
		tpl.Add("type", FileType(i->name));
	}
	
	tpl.Add("total_files", files.size());
	
	return tpl.Get();
}

std::string HtmlShare()
{
	ui::SFStatsContainer v = ui::GetOrderedSFStatistics(prefSort.Get(wui::sharedFiles));
	Template tpl( "share.tpl" );
	for(ui::SFStatsContainer::iterator i = v.begin(); i != v.end(); ++i ) 
	{
		tpl.Add("name", GetFileName(i->name));
		tpl.Add("path", GetFilePath(i->name));
		tpl.Add("size", ui::HumanReadable(i->size));
		tpl.Add("type", FileType(i->name));
		tpl.Add("hits", i->hits);
		tpl.Add("requests", i->requests);
	}
	tpl.Add( "total_files", v.size() );
	
	return tpl.Get();
}

std::string HtmlHome()
{
	SearchManager::IDList ids = search_manager.GetIDs();
	Template home("home.tpl");
	home.Add("full_name", MY_FULL_NAME);
	home.Add("total_downloads", download_manager.CountDownloads());
	home.Add("total_uploads", upload_manager.CountUploads());
	home.Add("total_searches", ids.size());
	home.Add("hr_avr_bw_in", ui::HumanReadable(traf_manager.GetAvrIn()));
	home.Add("hr_avr_bw_out", ui::HumanReadable(traf_manager.GetAvrOut()));

	std::string version;
	std::string vlink;
	std::string vcomments;
	updatesWatcher.GetNewVersion(version, vlink, vcomments);
	boost::replace_all(vcomments, "\n", "<br>");
	home.Add("version", version);
	home.Add("vlink", vlink);
	home.Add("vcomments", vcomments);

	std::vector <G2NodeInfo> inf(net_manager.GetNeighborsInfo());
	
	for(uint i = 0; i < inf.size(); i++) {
		home.Add("num", i + 1);
		home.Add("address", AddrToStr(inf[i].node_info.address));
		
		if(inf[i].g2mode) home.Add("status", "connected");
		else if(inf[i].connecting) home.Add("status", "connecting");
		else if(inf[i].handshaking) home.Add("status", "handshaking");
	}
	
	return home.Get();
}

std::string HtmlLog()
{
	Template tpl("log.tpl");
	Verbose::History hist = verb.GetHistory();
	
	for(Verbose::History::iterator i = hist.begin(); i != hist.end(); i++) {
		tpl.Add("level", i->first);
		tpl.Add("line", i->second);
	}

	return tpl.Get();
}

std::string HtmlDownloads()
{
	Template tpl("downloads.tpl");
	Template tpl_dlr("downloaders.tpl");
	
	ui::IDList ids = ui::GetOrderedDownloadsIDs(prefSort.Get(wui::activeDownloads));
	tpl.Add("total_downloads", ids.size());
	tpl.Add("expanded", settings.webui.expanded_downloads);
	for(uint i = 0; i < ids.size(); i++) 
	{
		DownloadInfo inf;
		if(!download_manager.GetDownloadInfo(ids[i], inf))
			continue;
		
		tpl.Add("download_name", AdaptString(inf.file_name));
		tpl.Add("download_size", ui::HumanReadable(inf.file_size));
		tpl.Add("download_rate", ToString(inf.avr_in/1024) + "kbps");
		tpl.Add("sources", inf.total_sources);
		tpl.Add("active_sources", inf.downloaders.size());
		tpl.Add("progress", inf.status == Download::MOVE ? "Moving" : ToString(ui::Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size)));
		tpl.Add("download_id", ids[i]);
		tpl.Add("priority", int(inf.priority));
		tpl.Add("dl_paused", inf.status == Download::PAUSED);
		tpl.Add("expanded_download", prefGeneral.Get(wui::showDownloaders));
		switch(inf.status)
		{
			case Download::TRANSFER: tpl.Add("status", "transfer"); break;
			case Download::HASH: tpl.Add("status", "hash"); break;
			case Download::MOVE: tpl.Add("status", "move"); break;
			case Download::DONE: tpl.Add("status", "done"); break;
			case Download::PAUSED: tpl.Add("status", "paused"); break;
			case Download::QUEUED: tpl.Add("status", "queued"); break;
			case Download::STOPPED: tpl.Add("status", "stopped"); break;
			case Download::ERROR: tpl.Add("status", "error"); break;
			case Download::CANCELED: tpl.Add("status", "canceled"); break;
		} 
		
		tpl_dlr.ClearValues();
		if(ToLower(prefGeneral.Get(wui::showDownloaders)) == "yes") {
			std::vector<DownloaderInfo>::iterator idlr;
			for(idlr = inf.downloaders.begin(); idlr != inf.downloaders.end(); idlr++) {
				tpl_dlr.Add("address", AddrToStr(idlr->address));
				tpl_dlr.Add("pushed", idlr->pushed);
			
				switch (idlr->status) {
					case Downloader::INIT: tpl_dlr.Add("status", "init"); break;
					case Downloader::IDLE: tpl_dlr.Add("status", "idle"); break;
					case Downloader::CONNECT: tpl_dlr.Add("status", "connect"); break;
					case Downloader::TRANSFER: tpl_dlr.Add("status", idlr->task == Downloader::FILE ? "file" : "tiger"); break;
					case Downloader::REPLY: tpl_dlr.Add("status", "reply"); break;
					case Downloader::QUEUED: tpl_dlr.Add("status", "queued"); break;
					case Downloader::CLOSED: tpl_dlr.Add("status", "closed"); break;
				};
				
				tpl_dlr.Add("left", ui::RankedNumber(idlr->offset, "&nbsp;"));
				tpl_dlr.Add("right", ui::RankedNumber(idlr->offset + idlr->length - 1, "&nbsp;"));
				tpl_dlr.Add("length", ui::RankedNumber(idlr->length, "&nbsp;"));
				tpl_dlr.Add("total", ui::HumanReadable(idlr->received_total));
				tpl_dlr.Add("qnum", idlr->queue_pos);
				tpl_dlr.Add("qsize", idlr->queue_total);
				tpl_dlr.Add("rate", ui::HumanReadable(idlr->avr_in));
			}
			tpl.Add("downloaders", tpl_dlr);
		}
		else tpl.Add("downloaders", "");

	}
	
	Statistics::DownloadedFilesType recently = statisticsManager.GetStatistics().recentlyDownloaded;
	for(Statistics::DownloadedFilesType::iterator i = recently.begin(); i != recently.end(); i++) 
	{
		tpl.Add("recently_name", i->first);
		tpl.Add("recently_type", FileType(i->first));
		
		int fd = open((settings.general.complete_folder + "/" + i->first).c_str(), O_RDONLY);
		if(fd >= 0) {
			tpl.Add("recently_size", ui::HumanReadable(lseek(fd, 0, SEEK_END)));
			close(fd);
		} else tpl.Add("recently_size", "");
	}

	return tpl.Get();
}

std::string HtmlDownloadInfo(uint32 id)
{
	DownloadInfo inf;
	if(!download_manager.GetDownloadInfo(id, inf))
		return "Can't get info for id: " + ToString(id);
	
	Template tpl("dlinfo.tpl");
	
	tpl.Add("id", id);
	tpl.Add("name", inf.file_name);
	tpl.Add("size", ToString(inf.file_size));
	tpl.Add("hrsize", ui::HumanReadable(inf.file_size));
	tpl.Add("progress", ui::Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size));
	tpl.Add("downloaders", inf.downloaders.size());
	tpl.Add("rate", ui::HumanReadable(inf.avr_in));
	tpl.Add("sha1", inf.sha1.Empty() ? "n/a" : inf.sha1.Encode());
	tpl.Add("ttr",  inf.ttr.Empty()  ? "n/a" : inf.ttr.Encode());
	tpl.Add("ed2k", inf.ed2k.Empty() ? "n/a" : inf.ed2k.Encode());
	tpl.Add("md5",  inf.md5.Empty()  ? "n/a" : inf.md5.Encode());
	tpl.Add("bp",  (inf.sha1.Empty() || inf.ttr.Empty()) ? "n/a" : inf.sha1.Encode() + "." + inf.ttr.Encode());
	tpl.Add("tiger_min", inf.tiger ? inf.valid_min : 0);
	
	std::map<FilePartStatus, std::pair<uint, uint64> > partsTable;
	FileMap::PartList parts = inf.file_map->Get();
	for(FileMap::PartList::iterator i = parts.begin(); i != parts.end(); ++i)
	{
		uint percent = 100 * double(double(i->Length()) / inf.file_size);
		tpl.Add("chunk_size", percent);
		switch (i->status) {
			case FP_EMPTY: tpl.Add("chunk_status", "empty"); break;
			case FP_FULL: tpl.Add("chunk_status", "full"); break; 
			case FP_VALID: tpl.Add("chunk_status", "valid"); break;
			case FP_INVALID: tpl.Add("chunk_status", "invalid"); break; 
			case FP_ACTIVE: tpl.Add("chunk_status", "active"); break;
			default: tpl.Add("chunk_status", "mixed");
		};
		partsTable[i->status].first++;
		partsTable[i->status].second += i->Length();
	}

	tpl.Add("parts_empty", partsTable[FP_EMPTY].first);
	tpl.Add("parts_empty_p", ui::Progress(partsTable[FP_EMPTY].second, inf.file_size));
	tpl.Add("parts_full", partsTable[FP_FULL].first);
	tpl.Add("parts_full_p", ui::Progress(partsTable[FP_FULL].second, inf.file_size));
	tpl.Add("parts_valid", partsTable[FP_VALID].first);
	tpl.Add("parts_valid_p", ui::Progress(partsTable[FP_VALID].second, inf.file_size));
	tpl.Add("parts_invalid", partsTable[FP_INVALID].first);
	tpl.Add("parts_invalid_p", ui::Progress(partsTable[FP_INVALID].second, inf.file_size));
	tpl.Add("parts_active", partsTable[FP_ACTIVE].first);
	tpl.Add("parts_active_p", ui::Progress(partsTable[FP_ACTIVE].second, inf.file_size));

	return tpl.Get();
}

std::string HtmlUploads()
{
	Template tpl("uploads.tpl");
	std::vector<UploadInfo> inf = upload_manager.GetUploadsInfo();
	tpl.Add("total_uploads", inf.size());
	
	for(uint i = 0; i < inf.size(); i++) {
		if(!inf[i].queued) {
			tpl.Add("a_name", AdaptString(inf[i].file_name));
			tpl.Add("a_size", ui::HumanReadable(inf[i].size));
			tpl.Add("a_rate", inf[i].avr_out/1024);
			tpl.Add("a_address", IpToStr(inf[i].ip));
			tpl.Add("a_nick", DecodeURL(inf[i].nick));
			tpl.Add("a_type", FileType(inf[i].file_name));
		} else {
			tpl.Add("q_name", AdaptString(inf[i].file_name));
			tpl.Add("q_address", IpToStr(inf[i].ip));
			tpl.Add("q_nick", DecodeURL(inf[i].nick));
			tpl.Add("q_type", FileType(inf[i].file_name));
		}
	}

	Statistics::UploadedFilesType uploaded = statisticsManager.GetStatistics().recentlyUploaded; 
	tpl.Add("total_history", uploaded.size());
	Statistics::UploadedFilesType::iterator i;
	
	int64 sum = 0;
	for(i = uploaded.begin(); i != uploaded.end(); ++i) 
		sum += i->bytesSent;
	tpl.Add("total_size", ui::HumanReadable(sum));
	
	for(i = uploaded.begin(); i != uploaded.end(); ++i) 
	{
		tpl.Add("h_name", AdaptString(i->file));
		tpl.Add("h_size", ui::HumanReadable(i->bytesSent));
		tpl.Add("h_address", IpToStr(i->ip));
		tpl.Add("h_nick", DecodeURL(i->nick));
		tpl.Add("h_type", FileType(i->file));
	}
	
	return tpl.Get();
	
}

std::string HtmlSettings()
{
	Template tpl("settings.tpl");
	tpl.Add("username", settings.general.user_name);
	tpl.Add("webuiport", settings.net.webui_port);
	
	std::string s;
	IpRanges::iterator ir;
	for(ir = settings.net.remote_ui_ranges.begin(); 
			  ir != settings.net.remote_ui_ranges.end(); ir++) {
		if(ir != settings.net.remote_ui_ranges.begin()) s += ", ";
		s += IpToStr(ir->first);
		if(ir->second) s += "-" + IpToStr(ir->second);
	}
	tpl.Add("remoteranges", s);
	
	tpl.Add("telnetport", settings.net.telnet_port);
	tpl.Add("statistics", settings.general.stats_file);
	tpl.Add("webuistyle", settings.webui.style);
	tpl.Add("listenport", settings.net.listen_port);
	tpl.Add("directable", settings.net.direct_able);
	tpl.Add("max_bw_in_kb", settings.net.max_bw_in / 1024);
	tpl.Add("max_bw_out_kb", settings.net.max_bw_out / 1024);
	
	s.clear();
	for(std::vector<std::string>::iterator i = settings.lib.folders.begin(); 
			  i != settings.lib.folders.end(); i++) 
		s += *i + "; ";
	tpl.Add("share", s);
	
	tpl.Add("complete", settings.general.complete_folder);
	tpl.Add("incomplete", settings.general.incomplete_folder);
	tpl.Add("maxhubs", settings.net.max_hubs);
	tpl.Add("uploadsperhost", settings.net.uploads_per_host);
	tpl.Add("maxuploads", settings.net.max_uploads);
	tpl.Add("queuesize", settings.net.queue_size);
	tpl.Add("maxdownloads", settings.net.max_downloads);
	tpl.Add("maxfiles", settings.net.max_files);
	tpl.Add("hashrate", settings.lib.hash_rate);
	
	return tpl.Get();
}

std::string HtmlSearches()
{
	Template tpl("searches.tpl");
	SearchManager::IDList ids = search_manager.GetIDs();
	tpl.Add("total_searches", ids.size());
	
	for(SearchManager::IDList::iterator i = ids.begin(); i != ids.end(); ++i) {
		ID id = *i;
		Search::Ptr search;
		if(search = search_manager.GetSearch(id))
		{
			tpl.Add("id", id);
		
			srch::Criteria descr = search->GetCriteria();
			srch::Status status = search->GetStatus();
			std::string str_criteria = Trim(descr.dn);
			if(descr.min) str_criteria += ", Min: " + ui::HumanReadable(descr.min);
			if(descr.max && descr.max != INFINITY) 
				str_criteria += ", Max: " + ui::HumanReadable(descr.max);
			tpl.Add("criteria", str_criteria);
			tpl.Add("extensions", ui::FormatExtensions(descr.extensions));	
			tpl.Add("hits", search->CountResults());
			tpl.Add("active", search->Active());
			tpl.Add("endless", status.endless);
		}
	}
	
	return tpl.Get();
}

std::string HtmlSearchResults(ID id)
{
	Template tpl("results.tpl");
	
	Search::Ptr search = search_manager.GetSearch(id);
	if(!search) 
		return "Bad search ID";
	//srch::ResultList results = search->GetResults();
	srch::Criteria descr = search->GetCriteria();

	tpl.Add("endless", search->GetStatus().endless);
	tpl.Add("dn", descr.dn);
	tpl.Add("id", id);
	if(descr.min) 
		tpl.Add("min", ui::HumanReadable(descr.min));
	if(descr.max) 
		tpl.Add("max", ui::HumanReadable(descr.max));
	if(!descr.extensions.empty()) 
		tpl.Add("extensions", ui::FormatExtensions(descr.extensions));
	
	ui::SRGroupContainer groups;
	if(!ui::GetOrderedSRGroups(id, groups, prefSort.Get(wui::searchResults)))
		return "Bad search ID (something wrong)";

	Template tpl_group("resultsgroup.tpl");

	for(ui::SRGroupContainer::iterator i = groups.begin(); i != groups.end(); ++i)
	{
		tpl_group.ClearValues();
		size_t showNames = 2;
		std::string fileType;
		for(ui::SearchResultGroup::RankedNames::iterator iName = i->names.begin(); iName != i->names.end() && showNames; ++iName, --showNames)
		{
			tpl_group.Add("name", AdaptString(iName->first));
			tpl_group.Add("rid", iName->second);
			tpl_group.Add("sid", id);
			if(fileType.empty())
				fileType = FileType(iName->first);

		}

		tpl.Add("name", tpl_group);
		tpl.Add("size", ui::HumanReadable(i->fileSize));
		tpl.Add("type", fileType);
		tpl.Add("sources", i->sources);
	}

	return tpl.Get();
}

