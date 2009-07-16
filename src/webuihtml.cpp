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

extern Settings settings;
extern Verbose verbose;
extern NetManager net_manager;
extern DownloadManager download_manager;
extern UploadManager upload_manager;
extern SearchManager search_manager;
extern TrafManager traf_manager;
extern bool shutdown;
extern ShareManager share_manager;

struct key_name{};
struct key_size{};
struct key_hits{};
struct key_requests{};
struct Item {
	Item(){}
	Item(const SharedFile& f): 
			name(RelativeName(f.name)), size(f.size), hits(f.hits), requests(f.requests) {}
	std::string name;
	int64 size;
	uint hits;
	uint requests;
};
typedef multi_index_container<
	Item, indexed_by<
		ordered_unique<
			tag<key_name>, BOOST_MULTI_INDEX_MEMBER(Item, std::string, name)>,
		ordered_non_unique<
			tag<key_size>, BOOST_MULTI_INDEX_MEMBER(Item, int64, size), std::greater<int64> >,
		ordered_non_unique<
			tag<key_hits>, BOOST_MULTI_INDEX_MEMBER(Item, uint, hits), std::greater<uint> >,
		ordered_non_unique<
			tag<key_requests>, BOOST_MULTI_INDEX_MEMBER(Item, uint, requests), std::greater<uint> >
	>
> UserShare;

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

struct Hit {
	ID id;
	std::string name;
	int64 size;
	Hit(ID i, std::string n, int64 s): id(i), name(n), size(s) {}
};

struct SearchResultGroup: public SearchResult {
	SearchResultGroup() {}
	SearchResultGroup(const SearchResult& res): SearchResult(res) {}
	int sources;
	std::map <std::string, ID> names;
};

typedef std::multimap <int, SearchResultGroup> ResultGroups;

std::string RankedNumber(int64 x)
{
	std::string s = ToString(x);
	std::string ss;
	for(int i = s.size() - 1, j = 1; i >= 0; --i, ++j) {
		ss.insert(0, 1, s[i]);
		if(j % 3 == 0 && i > 0)
			ss = "&nbsp;" + ss;
	}
	return ss;	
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
	else if(ext == "avi" || ext == "mp4" || ext == "mpeg" || ext == "mpg") 
		return "video";
	else if (ext == "mp3" || ext == "wav" || ext == "mid" || ext == "ogg")
		return "audio";
	else if (ext == "rar" || ext == "zip" || ext == "cab")
		return "archive";
	else if (ext == "exe" || ext == "com")
		return "virus"; //most likely =)
	else if (ext == "iso" || ext == "nrg")
		return "iso";
	else if (ext == "pdf" || ext == "doc" || ext == "txt" || ext == "chm" || ext == "docx" || ext == "odt" || ext == "rtf")
		return "doc";
	else if (ext == "bmp" || ext == "psd" || ext == "gif" || ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "xcf")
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
	settings.net.queue_size = st.net.queue_size;
	settings.net.uploads_per_host = st.net.uploads_per_host;
	settings.net.remote_ui_ranges = st.net.remote_ui_ranges;
	settings.lib.hash_rate = st.lib.hash_rate;
	settings.webui.style = st.webui.style;
	UpdateStyle();
	
	return FormatStatus(out);
}

void UpdateStyle()
{
	std::string style = settings.webui.style.empty() ? "default" : settings.webui.style;
	Template::SetRootDir("webui/" + style);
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
	if(cmd == ui::key_home || scommand.empty()) return FormatPage(HtmlHome(), "home");
	else if (cmd == ui::key_dl) {
		if((request.Has(ui::key_srch) && request.Has(ui::key_id)) || request.Has(ui::key_link)) {
			DownloadRequest dlrq;
			status_only = true;
			ID id = 0;
			if(request.Has(ui::key_link)) {
				if(TranslateLink(request.GetString(ui::key_link), dlrq)) {
					id = download_manager.CreateDownload(dlrq);
				}
				else 
					return FormatStatus("Can't parse link");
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
			
			return FormatStatus(id > 0 ? "New download created. ID: " + ToString(id) : "Can't create download");
		}
			
		if(request.Has(ui::key_stop)) {
			if(!download_manager.StopDownload(request.GetInt(ui::key_stop)))
				return FormatStatus("Can't pause download: " + ToString(request.GetInt(ui::key_stop)));
		}
		
		if(request.Has(ui::key_resume)) {
			if(!download_manager.StartDownload(request.GetInt(ui::key_resume)))
				return FormatStatus("Can't start download: " + ToString(request.GetInt(ui::key_resume)));
		}
		
		
		if(request.Has(ui::key_info)) {
			return FormatPage(HtmlDownloadInfo(request.GetInt(ui::key_info)) + "<br>" + HtmlDownloads(), "downloads");
		}
		
		if(request.Has(ui::key_del)) {
			if(!download_manager.CancelDownload(request.GetInt(ui::key_del))) 
				return FormatStatus("Can't remove download");
		}
			
			//ShowDownloads();
			
		if(!status_only) {
			if(request.Has(ui::key_expand))
				settings.webui.expanded_downloads = request.GetInt(ui::key_expand);
			return FormatPage(HtmlDownloads(), "downloads");
		}
	}
		
	else if (cmd == ui::key_upl) return FormatPage(HtmlUploads(), "uploads");
	else if (cmd == ui::key_log) return FormatPage(HtmlLog(), "log");
	else if (cmd == ui::key_incoming) {
		if(request.Has(ui::key_del)) { 
			unlink(DecodeURL(settings.general.complete_folder + "/" + request.GetString(ui::key_del)).c_str());
			download_manager.RemoveRecently(request.GetString(ui::key_del));
		}
		
		return FormatPage(HtmlIncoming(), "incoming");
	}
	else if ( cmd == "share" ) {
		return FormatPage( HtmlShare(), "share" );
	}
	else if (cmd == ui::key_srch) {
		std::string html;
		if(request.Has(ui::key_show)) 
			return FormatPage( HtmlSearchResults(request.GetInt(ui::key_show)) );
		else if(request.Has(ui::key_dn)) {
			SearchDescriptor descr;
			
			descr.dn = ToLower(DecodeURL(request.GetString(ui::key_dn)));
			
			if (request.Has(ui::key_min)) 
				descr.min = GetSizeValue(ToLower(request.GetString(ui::key_min)).c_str());
			if (request.Has(ui::key_max)) 
				descr.max = GetSizeValue(ToLower(request.GetString(ui::key_max)).c_str());

			if (descr.min > 0 && descr.max == 0) descr.max = INFINITY;
			
			if(descr.dn.size() >= 3 && descr.min >= 0 && descr.max >= 0)
				search_manager.Create(descr);
			else 
				return FormatStatus("Can't create search"); 
		} 
		else if(request.Has(ui::key_del)) {
			int id = request.GetInt(ui::key_del);
			GUID guid;
			if(!search_manager.Remove(id))
				return FormatStatus("Can't remove search " + ToString(id));
	
		}	
		else if(request.Has(ui::key_stop)) {
			int id = request.GetInt(ui::key_stop);
			GUID guid;
			if(!search_manager.Stop(id))
				return FormatStatus("Can't stop search " + ToString(id));
	
		}
		
		else if(request.Has(ui::key_resume)) {
			int id = request.GetInt(ui::key_resume);
			GUID guid;
			if(!search_manager.Resume(id))
				return FormatStatus("Can't resume search " + ToString(id));
			
		} 
		return FormatPage(html + HtmlSearches(), "search", "onload = \"document.search.dn.focus()\"");	
	}
		
	else if(cmd == ui::key_settings) {
		if(request.IsEmpty()) return FormatPage(HtmlSettings(), "settings");
		else return ApplySettings(request);
	}
	else if(cmd == ui::key_kill) shutdown = true;
	
	else return FormatStatus("Unknown command");
	
//	page += GetTemplate("footer.tpl");
	
//	return page;
	return "";
}

std::string HtmlIncoming()
{
	Template tpl("incoming.tpl");
	
	std::set<std::string> files;
	
	FindFiles(settings.general.complete_folder, files, false, 0);
	
	for(std::set<std::string>::iterator i = files.begin(); i != files.end(); i++) {
		int fd = open(i->c_str(), O_RDONLY);
		if(fd >= 0) {
			
			tpl.Add("name", i->substr(i->find_last_of("/") + 1));
			tpl.Add("size", HumanReadable(lseek(fd, 0, SEEK_END)));
			tpl.Add("type", FileType(*i));
			close(fd);
		}
	}
	
	tpl.Add("total_files", files.size());
	
	return tpl.Get();
}

std::string HtmlShare()
{
	UserShare sh;
	share_manager.Dump<Item>(std::inserter(sh, sh.begin()));
	Template tpl( "share.tpl" );
	UserShare::index_iterator<key_requests>::type i;
	for( i = sh.get<key_requests>().begin(); i != sh.get<key_requests>().end(); i++ ) {
		tpl.Add( "name", i->name );
		tpl.Add( "size", HumanReadable( i->size ) );
		tpl.Add( "type", FileType( i->name ) );
		tpl.Add( "hits", i->hits );
		tpl.Add( "requests", i->requests );
	}
	
	tpl.Add( "total_files", sh.size() );
	
	return tpl.Get();
}

std::string HtmlHome()
{
	Template home("home.tpl");
	home.Add("full_name", MY_FULL_NAME);
	home.Add("total_downloads", download_manager.CountDownloads());
	home.Add("total_uploads", upload_manager.CountUploads());
	home.Add("total_searches", search_manager.CountUserSearches());
	home.Add("hr_avr_bw_in", HumanReadable(traf_manager.GetAvrIn()));
	home.Add("hr_avr_bw_out", HumanReadable(traf_manager.GetAvrOut()));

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
	
	std::vector<ID> ids = download_manager.GetIds();
	tpl.Add("total_downloads", ids.size());
	tpl.Add("expanded", settings.webui.expanded_downloads);
	for(uint i = 0; i < ids.size(); i++) 
	{
		DownloadInfo inf;
		if(!download_manager.GetDownloadInfo(ids[i], inf))
			continue;
		
		tpl.Add("download_name", AdaptString(inf.file_name));
		tpl.Add("download_size", HumanReadable(inf.file_size));
		tpl.Add("download_rate", ToString(inf.avr_in/1024) + "kbps");
		tpl.Add("sources", inf.total_sources);
		tpl.Add("progress", inf.status == Download::MOVE ? "Moving" : ToString(Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size)));
		tpl.Add("download_id", ids[i]);
		tpl.Add("dl_paused", inf.paused);
		tpl.Add("expanded_download", settings.webui.expanded_downloads);
		
		tpl_dlr.ClearValues();
		if(settings.webui.expanded_downloads) {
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
				
				tpl_dlr.Add("left", RankedNumber(idlr->offset));
				tpl_dlr.Add("right", RankedNumber(idlr->offset + idlr->length - 1));
				tpl_dlr.Add("length", RankedNumber(idlr->length));
				tpl_dlr.Add("qnum", idlr->queue_pos);
				tpl_dlr.Add("qsize", idlr->queue_total);
				tpl_dlr.Add("rate", HumanReadable(idlr->avr_in));
			}
			tpl.Add("downloaders", tpl_dlr);
		}
		else tpl.Add("downloaders", "");

	}
	
	CompletedDownloads dls = download_manager.GetDownloaded();
	for(CompletedDownloads::iterator i = dls.begin(); i != dls.end(); i++) {
		tpl.Add("recently_name", i->first);
		tpl.Add("recently_type", FileType(i->first));
		
		int fd = open((settings.general.complete_folder + "/" + i->first).c_str(), O_RDONLY);
		if(fd >= 0) {
			tpl.Add("recently_size", HumanReadable(lseek(fd, 0, SEEK_END)));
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
	tpl.Add("hrsize", HumanReadable(inf.file_size));
	tpl.Add("progress", Progress(inf.file_map->BytesInParts(FP_FULL | FP_VALID), inf.file_size));
	tpl.Add("downloaders", inf.downloaders.size());
	tpl.Add("rate", HumanReadable(inf.avr_in));
	tpl.Add("sha1", inf.sha1.Empty() ? "n/a" : inf.sha1.Encode());
	tpl.Add("ttr",  inf.ttr.Empty()  ? "n/a" : inf.ttr.Encode());
	tpl.Add("ed2k", inf.ed2k.Empty() ? "n/a" : inf.ed2k.Encode());
	tpl.Add("md5",  inf.md5.Empty()  ? "n/a" : inf.md5.Encode());
	tpl.Add("bp",  (inf.sha1.Empty() || inf.ttr.Empty()) ? "n/a" : inf.sha1.Encode() + "." + inf.ttr.Encode());
	tpl.Add("tiger_min", inf.tiger ? inf.valid_min : 0);
	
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
	}
/*	
	int64 chunks = inf.chunks.size();
	tpl.Add("chunks", chunks);
	tpl.Add("chunk_size", CHUNK_SIZE);
	
	const int max_in_row = 100;
	const int max_rows = 16;
	const int total_blocks = max_in_row * max_rows;
	int chunks_per_block = chunks > total_blocks ? chunks / total_blocks + 1 : 1;
	int chunks_in_row = 0;


	
	Template tpl_chunk("chunk.tpl");
	std::string row;
	//std::string smap = "<table align = center cellspacing = 1, cellpadding=0, border = 0>\n <tr>";
	for(int i = 0; i < chunks; i += chunks_per_block) {
		tpl_chunk.ClearValues();
		ChunkState cs = CS_NONE;
		
		for(int j = 0; j < chunks_per_block && i + j < chunks; j++) 
			cs |= inf.chunks[i + j].state;
		
		switch (cs) {
			case CS_EMPTY: tpl_chunk.Add("state", "empty"); break;
			case CS_FULL: tpl_chunk.Add("state", "full"); break; 
			case CS_VALID: tpl_chunk.Add("state", "valid"); break;
			case CS_INVALID: tpl_chunk.Add("state", "invalid"); break; 
			case CS_ACTIVE: tpl_chunk.Add("state", "active"); break;
			default: tpl_chunk.Add("state", "mixed");
		};
		
		if(chunks_in_row == 0) tpl.Add("offset", RankedNumber(i * CHUNK_SIZE));
		
		row += tpl_chunk.Get();
//		smap += "<td bgcolor = " + color + " width = 5></td>";
		
		chunks_in_row++;
		
		if(chunks_in_row == max_in_row) {
			//smap += "</tr><tr>";
			tpl.Add("map_row", row);
			row.clear();
			chunks_in_row = 0;
		}
		
	}
	if(chunks_in_row) {
		tpl_chunk.ClearValues();
		tpl_chunk.Add("state", 0);
		for(int i = chunks_in_row; i < max_in_row; i++) {
			row += tpl_chunk.Get();
		}
		tpl.Add("map_row", row);
	}
	*/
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
			tpl.Add("a_size", HumanReadable(inf[i].size));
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

	UploadManager::History hist = upload_manager.GetHistory();
	tpl.Add("total_history", hist.size());
	UploadManager::History::iterator it_hist;
	
	int64 sum = 0;
	for(it_hist = hist.begin(); it_hist != hist.end(); it_hist++) 
		sum += it_hist-> size;
	tpl.Add("total_size", HumanReadable(sum));
	
	for(it_hist = hist.begin(); it_hist != hist.end(); it_hist++) {
		tpl.Add("h_name", AdaptString(it_hist->file_name));
		tpl.Add("h_size", HumanReadable(it_hist->size));
		tpl.Add("h_address", IpToStr(it_hist->ip));
		tpl.Add("h_nick", DecodeURL(it_hist->nick));
		tpl.Add("h_type", FileType(it_hist->file_name));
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
	tpl.Add("hashrate", settings.lib.hash_rate);
	
	return tpl.Get();
}

std::string HtmlSearches()
{
	Template tpl("searches.tpl");
	SearchDescriptor descr;
	SearchStatus stat;
	std::set<ID> ids = search_manager.UserSearches();
	tpl.Add("total_searches", ids.size());
	
	for(std::set<ID>::iterator i = ids.begin(); i != ids.end(); i++) {
		ID id = *i;
		if(!search_manager.GetUserSearch(id, &descr, &stat, 0)) continue;
		tpl.Add("id", id);
		
		std::string str_criteria = Trim(descr.dn);
		if(descr.min) str_criteria += ", Min: " + HumanReadable(descr.min);
		if(descr.max && descr.max != INFINITY) 
			str_criteria += ", Max: " + HumanReadable(descr.max);
		tpl.Add("criteria", str_criteria);
		
		tpl.Add("hits", stat.hits);
		tpl.Add("active", stat.active);
	}
	
	return tpl.Get();
}

/*void MakeResultGroups(const SearchResults& results, ResultGroups& groups)
{
	//only for SHA1 now
	typedef std::map <Hashes::SHA1, SearchResultGroup> Hashes::Groups;
	Hashes::Groups hash_groups;
	if(results.empty()) std::cout << "Results empty" << std::endl;
	for(SearchResults::const_iterator i = results.begin(); i != results.end(); i++) {
		if(i->hit.sha1.Empty()) 
			continue;
		std::cout << i->hit.sha1.Encode() << std::endl;
		Hashes::Groups::iterator it_gr = hash_groups.find(i->hit.sha1);
		if(it_gr == hash_groups.end()) {
			SearchResultGroup gr(*i);
			gr.sources = 1;
			gr.names[i->hit.dn] = i->id;
			hash_groups[i->hit.sha1] = gr;
		}
		else {
			it_gr->second.sources++;
			it_gr->second.names[i->hit.dn] = i->id;
		}
	}
	
	for(Hashes::Groups::iterator i = hash_groups.begin(); i != hash_groups.end(); i++) 
		groups.insert(std::pair<int, SearchResultGroup> (i->second.sources, i->second));
	
}*/

std::string HtmlSearchResults(ID id)
{
	Template tpl("results.tpl");
	
	SearchResults results;
	SearchDescriptor descr;
	if(!search_manager.GetUserSearch(id, &descr, 0, &results)) return "Bad search ID";
	tpl.Add("dn", descr.dn);
	if(descr.min) tpl.Add("min", HumanReadable(descr.min));
	if(descr.max) tpl.Add("max", HumanReadable(descr.max));
	
	Template tpl_group("resultsgroup.tpl");
	typedef std::vector<Hit> Group;
	typedef std::map <Hashes::SHA1, Group> Groups;
	Groups groups;
	
	//Grouping by {SHA1, vector<Hits>}
	for(SearchResults::const_iterator i = results.begin(); i != results.end(); i++) {
		if(!i->hit.sha1.Empty() && !i->hit.dn.empty()) 
			groups[i->hit.sha1].push_back(Hit(i->id, i->hit.dn, i->hit.size));
	}
	
	//Mapping {number of results, vector<Hits>::iterator}
	typedef std::multimap<int, Groups::iterator> Top;
	Top top;
	for(Groups::iterator i = groups.begin(); i != groups.end(); i++) 
		top.insert(std::pair<int, Groups::iterator>(i->second.size(), i));

	for(Top::reverse_iterator itop = top.rbegin(); itop != top.rend(); itop++) {
		tpl_group.ClearValues();
		
		Group& gr = itop->second->second;
		//get two most common names
		std::map <std::string, int> names_top;
		for(Group::iterator igr = gr.begin(); igr != gr.end(); igr++) 
			names_top[igr->name]++;
		
		const int MAX_NAMES = 2;
		std::vector<std::pair<int, std::string> > max_vec(MAX_NAMES);
		for(std::map<std::string, int>::iterator i_name = names_top.begin(); i_name != names_top.end(); i_name++) {
			if(max_vec[0].first < i_name->second) {
				for(uint i = 1; i < max_vec.size(); i++) max_vec[i] = max_vec[i-1];
				max_vec[0].first = i_name->second;
				max_vec[0].second = i_name->first;
			}
		}
		
		int64 sz;
		std::string file_type;
		for(uint i = 0; i < max_vec.size(); i++) {
			Group::iterator i_hit;
			for(i_hit = gr.begin(); i_hit != gr.end() && i_hit->name != max_vec[i].second; i_hit++);
			if(i_hit == gr.end()) break;
			tpl_group.Add("rid", i_hit->id);
			tpl_group.Add("sid", id);
			tpl_group.Add("name", AdaptString(i_hit->name));
			if(file_type.empty()) file_type = FileType(i_hit->name);
			sz = i_hit->size;
			
		}
		tpl.Add("name", tpl_group);
		tpl.Add("size", HumanReadable(sz));
		tpl.Add("type", file_type);
		tpl.Add("sources", gr.size());
	}
	return tpl.Get();
}
