#include "webuihtml.h"
#include "settings.h"
#include "misc.h"
#include "netmanager.h"
#include "html.h"
#include "download.h"
#include "downloadmanager.h"
#include "uploadmanager.h"
#include "searchmanager.h"
#include "trafmanager.h"
#include <map>
#include <fstream>
#include "verbose.h"

std::string Template::root_dir;

extern Settings settings;
extern Verbose verbose;
extern NetManager net_manager;
extern DownloadManager download_manager;
extern UploadManager upload_manager;
extern SearchManager search_manager;
extern TrafManager traf_manager;

const int MAX_DEEP = 10;
const int MAX_TEMPLATE_SIZE = 120 * 1024;

std::map <std::string, Template> templates;

struct SearchResultGroup: public SearchResult {
	SearchResultGroup() {}
	SearchResultGroup(const SearchResult& res): SearchResult(res) {}
	int sources;
	std::map <std::string, ID> names;
};

typedef std::multimap <int, SearchResultGroup> ResultGroups;


html::Label CenterCell(const std::string& str, bool bold = false);
html::Label LeftCell(const std::string& str, bool bold = false);
html::Label RightCell(const std::string& str, bool bold = false);
std::string Nobr(const std::string& str);
void AddHTMLPair(html::Table& tbl, std::string key, std::string val);
std::string RankedNumber(int64 x);
//std::string NobrHumanReadable(int64 x);
//bool LoadTemplateChain(const std::string& fname, std::string& out, int deep = 0);


std::string SecondWord(const std::string& str)
{
	std::string out;
	int i = 0;
	while(i < str.size() && str[i] == ' ') i++;
	while(i < str.size() && str[i] != ' ') i++;
	while(i < str.size() && str[i] == ' ') i++;
	int pos = i;
	while(i < str.size() && str[i] != ' ') i++;
	if(pos < i) out = str.substr(pos, i - pos);
	
	return out;
}

std::string MakeLink(const std::string& target, const std::string& text)
{
	return "<a href = \"" + target + "\">" + text + "</a>";
}

Template LoadTemplate(const std::string& str)
{
	Template tpl;
	const std::string fname = str + ".tpl";
	if(!tpl.Load(fname))
		tpl.Set("Can't open template " + fname);
	
	return tpl;
}

std::string RankedNumber(int64 x)
{
	std::string s = itos64(x);
	std::string ss;
	for(int i = s.size() - 1, j = 1; i >= 0; i--, j++) {
		ss.insert(0, 1, s[i]);
		if(j % 3 == 0)
			ss = "&nbsp;" + ss;
	}
	return ss;
	
}

/*std::string FancyColor(bool noreset = true)
{
	static uint x = 0;
	
	if(!noreset) x = 0;
	
	x++;
	
	return x % 2 ? "#FAFAFA" : "#DFDFDF";
}*/

void AddHTMLPair(html::Table& tbl, std::string key, std::string val)
{
	html::Row r;
	r.Add(key);
	r.Add(html::Cell("", "10"));
	r.Add(html::Label(val, true));
	tbl.Add(r);
}

std::string AdaptString(std::string str)
{
	const int max = 40;
	
	for(int i = 1; i < str.size(); i++) {
//		if(str[i] == '<' || str[i] == '>') str.erase(i--, 1);
		if(i % max == 0 && str.size() - i > 5)
			str.insert(i, " "); 
	}
	
	return str;
	
	
}

void Separate(html::Row& row)
{
	row.Add(html::Cell("", "10"));
}

html::Label CenterCell(const std::string& str, bool bold)
{
	html::Label lb(str, bold, html::CENTER);
	return lb;
}

html::Label RightCell(const std::string& str, bool bold)
{
	html::Label lb(str, bold, html::RIGHT);
	return lb;
}

html::Label LeftCell(const std::string& str, bool bold)
{
	html::Label lb(str, bold, html::LEFT);
	return lb;
}

html::Table FancyTable()
{
	html::Table tbl;
	tbl.SetColorAlteration("#FAFAFA", "#DFDFDF");
	tbl.padding = "3";
	tbl.spacing = "0";
	tbl.border = "0";
	return tbl;
}

std::string Nobr(const std::string& str)
{
	return "<nobr>" + str + "</nobr>";
}

/*std::string NobrHumanReadable(int64 x)
{
	return "<nobr>" + ::HumanReadable(x) + "</nobr>";
}*/

bool OnTag(std::string key, std::string& out)
{
	key = ToLower(key);
	if(key == "current_settings") out = KeyCurrentSettings();
	else if (key == "full_name") out = sharelin_full_name;
//	else if (key == "neighbors") out = KeyNeighbors();
	else if (key == "verbose_history") out = HtmlLog();
	else if (key == "total_downloads") out = itos(download_manager.CountDownloads());
	else if (key == "total_downloaders") out = itos(download_manager.CountDownloaders());
	else if (key == "total_uploads") out = itos(upload_manager.CountUploads());
	else if (key == "total_searches") out = itos(search_manager.CountUserSearches());
	else if (key == "hr_avr_bw_in") out = HumanReadable(traf_manager.GetAvrIn());
	else if (key == "hr_avr_bw_out") out = HumanReadable(traf_manager.GetAvrOut());
	else if (key == "avr_bw_in") out = itos(traf_manager.GetAvrIn());
	else if (key == "avr_bw_out") out = itos(traf_manager.GetAvrOut());
	else if (key == "downloads") out = HtmlDownloads();
	else if (key == "downloaders") out = HtmlDownloaders();
//	else if (key == "recentlydownloaded") out = HtmlRecentlyDownloaded();
	else if (key == ToLower(opt::user_name)) out = settings.general.user_name;
	else if (key == ToLower(opt::max_hubs)) out = itos(settings.net.max_hubs);
	else if (key == "max_bw_in_kb") out = itos(settings.net.max_bw_in / 1024);
	else if (key == "max_bw_out_kb") out = itos(settings.net.max_bw_out / 1024);
	else if (key == "hashrate") out = itos(settings.lib.hash_rate);
	else if (key == ToLower(opt::uploads_per_host)) out = itos(settings.net.uploads_per_host);
	else if (key == ToLower(opt::listen_port)) out = itos(settings.net.listen_port);
	else if (key == ToLower(opt::max_uploads)) out = itos(settings.net.max_uploads);
	else if (key == ToLower(opt::max_downloads)) out = itos(settings.net.max_downloads);
	else if (key == ToLower(opt::webui_port)) out = itos(settings.net.webui_port);
	else if (key == ToLower(opt::telnet_port)) out = itos(settings.net.telnet_port);
	else if (key == ToLower(opt::queue_size)) out = itos(settings.net.queue_size);
	else if (key == ToLower(opt::direct_able)) out = itos(settings.net.direct_able);
	else if (key == ToLower(opt::share)) {
		std::string s;	
		for(std::vector<std::string>::iterator i = settings.lib.folders.begin(); 
				  i != settings.lib.folders.end(); i++) 
			s += *i + "; ";
		out = s;
	}
	else if (key == ToLower(opt::stats_file)) out = settings.general.stats_file;
	else if (key == ToLower(opt::complete)) out = settings.general.complete_folder;
	else if (key == ToLower(opt::incomplete)) out = settings.general.incomplete_folder;
	else if (key == ToLower(opt::remote_ranges)) {
		std::string s;
		IpRanges::iterator ir;
		for(ir = settings.net.remote_ui_ranges.begin(); 
				  ir != settings.net.remote_ui_ranges.end(); ir++) {
			if(ir != settings.net.remote_ui_ranges.begin()) s += ", ";
			s += IpToStr(ir->first);
			if(ir->second) s += "-" + IpToStr(ir->second);
		}
		out = s;
	}
	else return false;
	
	return true;
}

/*std::string TemplateKey(std::string key)
{
	key = ToLower(key);
	if(key == "current_settings") return KeyCurrentSettings();
	else if (key == "full_name") return sharelin_full_name;
	else if (key == "neighbors") return KeyNeighbors();
	else if (key == "total_downloads") return itos(download_manager.CountDownloads());
	else if (key == "total_downloaders") return itos(download_manager.CountDownloaders());
	else if (key == "total_uploads") return itos(upload_manager.CountUploads());
	else if (key == "total_searches") return itos(search_manager.CountSearches());
	else if (key == "hr_avr_bw_in") return HumanReadable(traf_manager.GetAvrIn());
	else if (key == "hr_avr_bw_out") return HumanReadable(traf_manager.GetAvrOut());
	else if (key == "avr_bw_in") return itos(traf_manager.GetAvrIn());
	else if (key == "avr_bw_out") return itos(traf_manager.GetAvrOut());
	else if (key == "downloads") return HtmlDownloads();
	else if (key == "downloaders") return HtmlDownloaders();
	else if (key == "hashrate") return itos(settings.lib.hash_rate);
	else if (key == ToLower(opt::user_name)) return settings.general.user_name;
	else if (key == ToLower(opt::max_hubs)) return itos(settings.net.max_hubs);
	else if (key == "max_bw_in_kb") return itos(settings.net.max_bw_in / 1024);
	else if (key == "max_bw_out_kb") return itos(settings.net.max_bw_out / 1024);
	else if (key == ToLower(opt::uploads_per_host)) return itos(settings.net.uploads_per_host);
	else if (key == ToLower(opt::listen_port)) return itos(settings.net.listen_port);
	else if (key == ToLower(opt::max_uploads)) return itos(settings.net.max_uploads);
	else if (key == ToLower(opt::max_downloads)) return itos(settings.net.max_downloads);
	else if (key == ToLower(opt::webui_port)) return itos(settings.net.webui_port);
	else if (key == ToLower(opt::telnet_port)) return itos(settings.net.telnet_port);
	else if (key == ToLower(opt::queue_size)) return itos(settings.net.queue_size);
	else if (key == ToLower(opt::direct_able)) return itos(settings.net.direct_able);
	else if (key == ToLower(opt::share)) {
		std::string s;	
		for(std::vector<std::string>::iterator i = settings.lib.folders.begin(); 
				  i != settings.lib.folders.end(); i++) 
			s += *i + "; ";
		return s;
	}
	else if (key == ToLower(opt::stats_file)) return settings.general.stats_file;
	else if (key == ToLower(opt::complete)) return settings.general.complete_folder;
	else if (key == ToLower(opt::incomplete)) return settings.general.incomplete_folder;
	else if (key == ToLower(opt::remote_ranges)) {
		std::string s;
		IpRanges::iterator ir;
		for(ir = settings.net.remote_ui_ranges.begin(); 
				  ir != settings.net.remote_ui_ranges.end(); ir++) {
			if(ir != settings.net.remote_ui_ranges.begin()) s += ", ";
			s += IpToStr(ir->first);
			if(ir->second) s += "-" + IpToStr(ir->second);
		}
		return s;
	}
	else return "FIXME: unknown key: " + key;
}
*/

std::string HtmlHome()
{
	Template home("home.tpl");
	home.Set("full_name", sharelin_full_name);
	home.Set("total_downloads", download_manager.CountDownloads());
	home.Set("total_uploads", upload_manager.CountUploads());
	home.Set("total_searches", search_manager.CountUserSearches());
	home.Set("hr_avr_bw_in", HumanReadable(traf_manager.GetAvrIn()));
	home.Set("hr_avr_bw_out", HumanReadable(traf_manager.GetAvrOut()));

//	Template row(home.SubTpl("download_row"));
//	FancyColor color;
	
	std::vector <G2NodeInfo> inf(net_manager.GetNeighborsInfo());
	
	for(int i = 0; i < inf.size(); i++) {
//		home.Set("color", color.Get());
		home.Set("num", i + 1);
		home.Set("address", AddrToStr(inf[i].node_info.address));
		
		if(inf[i].g2mode) home.Set("status", "connected");
		else if(inf[i].connecting) home.Set("status", "connecting");
		else if(inf[i].handshaking) home.Set("status", "handshaking");
		
//		home.Append("neighbors", row);
	}
	
	return home.Get();
}

std::string HtmlLog()
{
	Template tpl("log.tpl");
	Verbose::History hist = verb.GetHistory();
	
	for(Verbose::History::iterator i = hist.begin(); i != hist.end(); i++) {
		tpl.Set("level", i->first);
		tpl.Set("line", i->second);
/*		html::Row row;
		std::string color;
		switch(i->first) {
			case 1: color = colorBAS; break;
			case 2: color = colorADV; break;
			case 3: color = colorDEV; break;
			default: continue;
		}
		row.Add(html::Cell("<font color = " + color + ">" + i->second + "</b></font>"));
		tbl.Add(row);*/
	}

/*	const std::string colorBAS = "#000000";
	const std::string colorADV = "#FF6600";
	const std::string colorDEV = "#0000FF";
	
	html::Table tbl = FancyTable();
	tbl.align = html::CENTER;
*/	
/*	Verbose::History hist = verb.GetHistory();
	for(Verbose::History::iterator i = hist.begin(); i != hist.end(); i++) {
		html::Row row;
		std::string color;
		switch(i->first) {
			case 1: color = colorBAS; break;
			case 2: color = colorADV; break;
			case 3: color = colorDEV; break;
			default: continue;
		}
		row.Add(html::Cell("<font color = " + color + ">" + i->second + "</b></font>"));
		tbl.Add(row);
	}
	const std::string legend = "Verbose levels: <font color = " + colorBAS + ">Basic</font>, " + 
			"<font color = " + colorADV + ">advanced</font>, " +
			"<font color = " + colorDEV + ">developer</font>";
	std::string out = "<H2 align = center>Log</H2> <div align=center>" + legend + "</div>";
	return out + tbl.Get();
	*/
	return tpl.Get();
}

std::string HtmlDownloaders()
{
	std::vector<DownloaderInfo> dlrinf = download_manager.GetDownloadersInfo();
	
	html::Table tbl = FancyTable();
	tbl.width = "100%";
	html::Row row;

	row.Add(CenterCell("Address", true)); Separate(row);
	row.Add(CenterCell("Task", true)); Separate(row);
	row.Add(CenterCell("Rate", true));

	tbl.Add(row);

	for(int i = 0; i < dlrinf.size(); i++) {
		row.Clear();

		std::string str_addr = AddrToStr(dlrinf[i].address);
			if(dlrinf[i].pushed) str_addr += " (p)";

		row.Add(LeftCell(str_addr)); Separate(row);
		
	std::string stask;
		DownloaderInfo& inf = dlrinf[i];
		
		switch (inf.task) {
			case DownloaderInfo::CONNECTING:
				stask = "Connecting";
				break;
			case DownloaderInfo::CLOSING:
				stask = "Closing connection";
				break;
			case DownloaderInfo::TIGER:
				stask = "Getting tiger tree";
				break;
			case DownloaderInfo::FILE:
				stask = AdaptString(inf.file_name);
				if( !inf.queue_pos && !inf.queue_total) 
					stask += " (" + itos64(inf.offset) + "-" + itos64(inf.offset + inf.length - 1) + ")";
			break;
		};
	
		row.Add(LeftCell(stask)); Separate(row);
	
		if(inf.queue_pos || inf.queue_total) {
			std::string squeue;
			squeue += Nobr("Q " + itos(inf.queue_pos) + " of " + itos(inf.queue_total));
			row.Add(LeftCell(squeue));
		}
		else 
			row.Add(RightCell(HumanReadable(inf.avr_in) + "ps"));
			
		
		tbl.Add(row);
	}

	return tbl.Get();

}

std::string HtmlRecentlyDownloaded()
{
	FancyColor color;
	CompletedDownloads dls = download_manager.GetDownloaded();
	Template tpl = LoadTemplate("recentlydownloaded");
	tpl.Set("fancycolor", color.Get());
	Template tpl_row = LoadTemplate("recentlydownloaded_row");
	
	for(CompletedDownloads::iterator i = dls.begin(); i != dls.end(); i++) {
		tpl_row.ClearValues();
		tpl_row.Set("fancycolor", color.Get());
		tpl_row.Set("name", i->first);
		tpl_row.Set("size", HumanReadable(i->second));
		tpl.Append("items", tpl_row);
	}

	return tpl.Get();

}

std::string::size_type GetNextTag(const std::string& str, std::string::size_type pos, std::string& tag)
{
	std::string::size_type pos_begin = str.find("##", pos);
	if(pos_begin == std::string::npos) return std::string::npos;
	
	std::string::size_type pos_end = str.find("##", pos_begin + 1);
	if(pos_end == std::string::npos) return std::string::npos;
	
	tag = str.substr(pos_begin + 2, pos_end - pos_begin - 2);
	
	return pos_begin;
}


std::string HtmlDownloads()
{
	Template tpl("downloads.tpl");
	
	std::vector<DownloadInfo> downloads_info = download_manager.GetDownloadsInfo();
	tpl.Set("total_downloads", downloads_info.size());
	for(int i = 0; i < downloads_info.size(); i++) {
		DownloadInfo inf = downloads_info[i];
		tpl.Set("download_name", AdaptString(inf.file_name));
		tpl.Set("download_size", HumanReadable(inf.file_size));
		tpl.Set("download_rate", itos(inf.avr_in/1024) + "kbps");
		tpl.Set("sources", inf.total_sources);
		tpl.Set("progress", inf.moving ? "Moving" : itos(Progress(inf.total_chunks - inf.missing_chunks, inf.total_chunks)) + "%");
		tpl.Set("download_id", inf.id);
		tpl.Set("dl_paused", inf.paused);
	}
	
	std::vector<DownloaderInfo> dlrinf = download_manager.GetDownloadersInfo();
	tpl.Set("total_downloaders", dlrinf.size());
	for(int i = 0; i < dlrinf.size(); i++) {
		tpl.Set("address", AddrToStr(dlrinf[i].address));
		tpl.Set("pushed", dlrinf[i].pushed);
			
		std::string stask;
		DownloaderInfo& inf = dlrinf[i];
		switch (inf.task) {
			case DownloaderInfo::CONNECTING:
				stask = "Connecting";
				break;
			case DownloaderInfo::CLOSING:
				stask = "Closing connection";
				break;
			case DownloaderInfo::TIGER:
				stask = "Getting tiger tree";
				break;
			case DownloaderInfo::FILE:
				stask = AdaptString(inf.file_name);
				if( !inf.queue_pos && !inf.queue_total) 
					stask += " (" + itos64(inf.offset) + "-" + itos64(inf.offset + inf.length - 1) + ")";
			break;
		};
		tpl.Set("task", stask);
	
		if(inf.queue_pos || inf.queue_total) {
			std::string squeue;
			squeue += Nobr("Q " + itos(inf.queue_pos) + " of " + itos(inf.queue_total));
			tpl.Set("downloader_rate", squeue);
		}
		else 
			tpl.Set("downloader_rate", HumanReadable(inf.avr_in) + "ps");
	}

	CompletedDownloads dls = download_manager.GetDownloaded();
	for(CompletedDownloads::iterator i = dls.begin(); i != dls.end(); i++) {
		tpl.Set("recently_name", i->first);
		tpl.Set("recently_size", HumanReadable(i->second));
	}

	return tpl.Get();
	
		
/*		row.Clear();
		row.Add(html::Link("/dl?info=" + itos(inf[i].id), LeftCell(AdaptString(inf[i].file_name)), html::CENTER)); Separate(row);
		row.Add(RightCell(HumanReadable(inf[i].file_size))); Separate(row);
		row.Add(RightCell(itos(inf[i].downloaders) + " (" + itos(inf[i].total_sources) + ")")); Separate(row);
		row.Add(RightCell(itos(inf[i].avr_in/1024) + "kbps")); Separate(row);
		
		if(inf[i].moving) row.Add(RightCell("Moving"));
		else row.Add(RightCell(itos(Progress(inf[i].total_chunks - inf[i].missing_chunks, inf[i].total_chunks)) + "%")); 
		Separate(row);
		
		html::Cell cell;
		cell.align = html::CENTER;
		cell.Add(html::Link("/dl?del=" + itos(inf[i].id), "delete"));
		cell.Add("&nbsp;&nbsp;");
		if(inf[i].paused)
			cell.Add(html::Link("/dl?resume=" + itos(inf[i].id), "resume"));
		else
			cell.Add(html::Link("/dl?stop=" + itos(inf[i].id), "pause"));
		row.Add(cell);
		tbl.Add(row);*/
	
	
	//return tpl.Get();
}

/*std::string KeyNeighbors()
{
	std::vector <G2NodeInfo> inf;
	net_manager.GetNeighborsInfo(inf);
	
	html::Table tbl = FancyTable();
	
	for(int i = 0; i < inf.size(); i++) {
		html::Row row;
		row.Add(html::Cell(itos(i+1)));
		row.Add(html::Cell(AddrToStr(inf[i].node_info.address)));
		
		if(inf[i].g2mode) row.Add(html::Cell("connected"));
		else if(inf[i].connecting) row.Add(html::Cell("connecting"));
		else if(inf[i].handshaking) row.Add(html::Cell("handshaking"));
		tbl.Add(row);
	}
	
	return tbl.Get();
}*/

std::string KeyCurrentSettings()
{
	return std::string();
}

std::string HtmlDownloadInfo(uint32 id)
{
	DownloadInfoEx inf;
	if(!download_manager.GetDownloadInfoEx(id, inf)) {
		return "Can't get info for id: " + itos(id);
	}
	
	Template tpl("dlinfo.tpl");
	
	tpl.Set("id", id);
	tpl.Set("name", inf.file_name);
	tpl.Set("size", itos64(inf.file_size));
	tpl.Set("hrsize", HumanReadable(inf.file_size));
	tpl.Set("progress", Progress(inf.total_chunks - inf.missing_chunks, inf.total_chunks));
	tpl.Set("downloaders", inf.downloaders);
	tpl.Set("rate", HumanReadable(inf.avr_in));
	tpl.Set("sha1", inf.sha1.IsEmpty() ? "n/a" : inf.sha1.GetBase32());
	tpl.Set("ttr",  inf.ttr.IsEmpty()  ? "n/a" : inf.ttr.GetBase32());
	tpl.Set("ed2k", inf.ed2k.IsEmpty() ? "n/a" : inf.ed2k.GetHex());
	tpl.Set("md5",  inf.md5.IsEmpty()  ? "n/a" : inf.md5.GetHex());
	tpl.Set("bp",  (inf.sha1.IsEmpty() || inf.ttr.IsEmpty()) ? "n/a" : inf.sha1.GetBase32() + "." + inf.ttr.GetBase32());
	tpl.Set("tiger_min", inf.tiger ? inf.valid_min : 0);
	
/*	html::Container cnt;
	cnt.Add(html::Header("Information on download ID: " + itos(id), 2, html::CENTER));
	
	html::Table tbl = FancyTable();
	tbl.spacing = "0";
	tbl.border = "0";
	tbl.SetColorAlteration();
	
	AddHTMLPair(tbl, "Name:", inf.file_name);
	AddHTMLPair(tbl, "Size:", itos64(inf.file_size) + " (" + 			
			HumanReadable(inf.file_size)+ ")");
	AddHTMLPair(tbl, "Progress:", itos(Progress(inf.total_chunks - inf.missing_chunks, inf.total_chunks)) + "%");
	AddHTMLPair(tbl, "Downloaders:", itos(inf.downloaders));
	AddHTMLPair(tbl, "Average rate:", HumanReadable(inf.avr_in));
	if(!inf.sha1.IsEmpty()) AddHTMLPair(tbl, "SHA1:", inf.sha1.GetBase32());
	if(!inf.ttr.IsEmpty()) AddHTMLPair(tbl, "TTR:", inf.ttr.GetBase32());
	if(!inf.sha1.IsEmpty() && !inf.ttr.IsEmpty()) 
		AddHTMLPair(tbl, "BP:", inf.sha1.GetBase32() + "." + inf.ttr.GetBase32());
	if(!inf.ed2k.IsEmpty()) AddHTMLPair(tbl, "ED2K:", inf.ed2k.GetHex());
	if(!inf.md5.IsEmpty()) AddHTMLPair(tbl, "MD5:", inf.md5.GetHex());
	if(inf.tiger) 
		AddHTMLPair(tbl, "Tiger Tree:", "available (block size: " + itos(inf.valid_min) + ")");
	else AddHTMLPair(tbl, "Tiger Tree:", "unavailable");

	cnt.Add(tbl);
	cnt.Add(html::LBreak());
	//std::string strc;
	//std::vector<std::pair<ChunkState, int> > seq;
*/	
/*	int row_max = 200;
	
	strc = "<table cellspacing = 1 cellpadding = 0 width = 100%>";
	
	for(int i = 0; i < inf.chunks.size(); i += row_max) {
		
		strc += "<tr height=3><td><table height=100% cellspacing=0 cellpadding = 0><tr>";
		
		for(int j = i; j < i + row_max && j < inf.chunks.size();) {
			ChunkState cs = inf.chunks[j].state;
			
			std::string color;
			switch (cs) {
				case CS_EMPTY: color = "#EEEEEE"; break;
				case CS_FULL: color = "#9999FF"; break;
				case CS_VALID: color = "#0000FF"; break;
				case CS_INVALID: color = "#FF0000"; break;
				case CS_ACTIVE: color = "#DDDDDD"; break;
			};
			
			int count = 0;
			while(j < inf.chunks.size() && j < i + row_max && inf.chunks[j].state == cs) {
				j++;
				count++;
			}
			strc += "<td bgcolor=" + color + " width=" + itos(count * 3) + "></td>";
			
		}
			
		strc += "</tr></table></td></tr>";
	}
	
	strc += "</table>";
*/
	
/*	for(int i = 0; i < inf.chunks.size();) {
		switch (inf.chunks[i].state) {
			case CS_EMPTY: strc += "E"; break;
			case CS_FULL: strc +=  "F"; break;
			case CS_VALID: strc += "V"; break;
			case CS_INVALID: strc += "I"; break;
			case CS_ACTIVE: strc += "A"; break;
		};
		strc += " ";
		if((i + 1) % 70 == 0) strc += "<br>";
	}
	*/

//	cnt.Add(strc);
	int64 chunks = inf.chunks.size();
	tpl.Set("chunks", chunks);
	tpl.Set("chunk_size", CHUNK_SIZE);
	
//	cnt.Add(html::Label("Chunks: <b>" + itos(chunks) + "</b>, chunk size: <b>" + itos(CHUNK_SIZE) + "</b>"));
	
	const int max_in_row = 100;
	const int max_rows = 16;
	const int total_blocks = max_in_row * max_rows;
	int chunks_per_block = chunks > total_blocks ? chunks / total_blocks + 1 : 1;
	
	
	int chunks_in_row = 0;
//	tbl.Clear();
//	tbl.spacing = "1";
//	html::Row row;

	std::map<byte, std::string> colors;
	colors[CS_EMPTY] = "#DDDDDD";
	colors[CS_FULL] = "#9999FF";
	colors[CS_VALID] = "#0000FF";
	colors[CS_INVALID] = "#000000";
	colors[CS_ACTIVE] = "#33DD55";
	colors[0] = "#333366"; //mixed
	
	tpl.Set("color_empty", colors[CS_EMPTY]);
	tpl.Set("color_full", colors[CS_FULL]);
	tpl.Set("color_valid", colors[CS_VALID]);
	tpl.Set("color_invalid", colors[CS_INVALID]);
	tpl.Set("color_active", colors[CS_ACTIVE]);
	tpl.Set("color_mixed", colors[0]);
	
	std::string smap = "<table align = center cellspacing = 1, cellpadding=0, border = 0>\n <tr>";
	for(int i = 0; i < chunks; i += chunks_per_block) {
		ChunkState cs = CS_NONE;
		for(int j = 0; j < chunks_per_block && i + j < chunks; j++) 
			cs |= inf.chunks[i + j].state;
		
		std::string color;
		switch (cs) {
			case CS_EMPTY: case CS_FULL: case CS_VALID: 
			case CS_INVALID: case CS_ACTIVE: color = colors[cs]; break;
			default: color = colors[0];
		};
		
//		html::Cell cell;
//		cell.bgcolor = color;
//		cell.width = "5";
//		cell.height = "5";
//		cell.Add(" ");
		if(chunks_in_row == 0) {
			smap += "<td align = right><b>" + RankedNumber(i * CHUNK_SIZE) + "</b>&nbsp;&nbsp</td>";
			//row.Add(html::Cell(html::Label(RankedNumber(i * CHUNK_SIZE) + "&nbsp;&nbsp;", true, html::RIGHT)));
		}
		smap += "<td bgcolor = " + color + " width = 5></td>";
		//row.Add(cell);
		chunks_in_row++;
		if(chunks_in_row == max_in_row) {
			smap += "</tr><tr>";
			//tbl.Add(row);
			//row.Clear();
			chunks_in_row = 0;
		}
		
	}
	if(chunks_in_row) {
		for(int i = chunks_in_row; i < max_in_row; i++) {
			smap += "<td bgcolor = #FFFFF></td>";
//			html::Cell cell;
//			cell.bgcolor = "#FFFFFF";
	//		cell.width = "2%";
//			row.Add(cell);
		}
		//tbl.Add(row);
	}
	smap += "</tr></table>";
	tpl.Set("map", smap);
	//cnt.Add(tbl);
	
/*	cnt.Add(	"<span style = \"color: " + colors[CS_EMPTY] + "\"><b>empty</b></span>, "
			"<span style = \"color: " + colors[CS_FULL] + "\"><b>not&nbsp;verified</b></span>, "
			"<span style = \"color: " + colors[CS_VALID] + "\"><b>valid</b></span>, "
			"<span style = \"color: " + colors[CS_ACTIVE] + "\"><b>active</b></span>, "
			"<span style = \"color: " + colors[0] + "\"><b>mixed</b></span>, "
			"<span style = \"color: " + colors[CS_INVALID] + "\"><b>invalid</b></span>"
		  );*/
	return tpl.Get();

}

std::string HtmlUploads()
{
	Template tpl("uploads.tpl");
	std::vector<UploadInfo> inf = upload_manager.GetUploadsInfo();
	tpl.Set("total_uploads", inf.size());
	
	for(int i = 0; i < inf.size(); i++) {
		if(inf[i].queued) {
			tpl.Set("a_name", AdaptString(inf[i].file_name));
			tpl.Set("a_size", HumanReadable(inf[i].size));
			tpl.Set("a_rate", inf[i].avr_out/1024);
			tpl.Set("a_address", IpToStr(inf[i].ip));
			tpl.Set("a_nick", inf[i].nick);
		} else {
			tpl.Set("q_name", AdaptString(inf[i].file_name));
			tpl.Set("q_address", IpToStr(inf[i].ip));
			tpl.Set("q_nick", inf[i].nick);
		}
	}

	UploadManager::History hist = upload_manager.GetHistory();
	tpl.Set("total_history", hist.size());
	UploadManager::History::iterator it_hist;
	
	int64 sum = 0;
	for(it_hist = hist.begin(); it_hist != hist.end(); it_hist++) 
		sum += it_hist-> size;
	tpl.Set("total_size", HumanReadable(sum));
	
	for(it_hist = hist.begin(); it_hist != hist.end(); it_hist++) {
		tpl.Set("h_name", AdaptString(it_hist->file_name));
		tpl.Set("h_size", HumanReadable(it_hist->size));
		tpl.Set("h_address", IpToStr(it_hist->ip));
		tpl.Set("h_nick", it_hist->nick);
	}
	
	return tpl.Get();
	
}

std::string HtmlSettings()
{
	Template tpl("settings.tpl");
	tpl.Set("username", settings.general.user_name);
	tpl.Set("webuiport", settings.net.webui_port);
	
	std::string s;
	IpRanges::iterator ir;
	for(ir = settings.net.remote_ui_ranges.begin(); 
			  ir != settings.net.remote_ui_ranges.end(); ir++) {
		if(ir != settings.net.remote_ui_ranges.begin()) s += ", ";
		s += IpToStr(ir->first);
		if(ir->second) s += "-" + IpToStr(ir->second);
	}
	tpl.Set("remoteranges", s);
	
	tpl.Set("telnetport", settings.net.telnet_port);
	tpl.Set("statistics", settings.general.stats_file);
	tpl.Set("listenport", settings.net.listen_port);
	tpl.Set("directable", settings.net.direct_able);
	tpl.Set("max_bw_in_kb", settings.net.max_bw_in / 1024);
	tpl.Set("max_bw_out_kb", settings.net.max_bw_out / 1024);
	
	s.clear();
	for(std::vector<std::string>::iterator i = settings.lib.folders.begin(); 
			  i != settings.lib.folders.end(); i++) 
		s += *i + "; ";
	tpl.Set("share", s);
	
	tpl.Set("complete", settings.general.complete_folder);
	tpl.Set("incomplete", settings.general.incomplete_folder);
	tpl.Set("maxhubs", settings.net.max_hubs);
	tpl.Set("uploadsperhost", settings.net.uploads_per_host);
	tpl.Set("maxuploads", settings.net.max_uploads);
	tpl.Set("queuesize", settings.net.queue_size);
	tpl.Set("maxdownloads", settings.net.max_downloads);
	tpl.Set("hashrate", settings.lib.hash_rate);
	
	return tpl.Get();
}

std::string HtmlSearches()
{
	Template tpl("searches.tpl");
	SearchDescriptor descr;
	SearchStatus stat;
	std::set<ID> ids = search_manager.UserSearches();
	tpl.Set("total_searches", ids.size());
	
	for(std::set<ID>::iterator i = ids.begin(); i != ids.end(); i++) {
		ID id = *i;
		if(!search_manager.GetUserSearch(id, &descr, &stat, 0)) continue;
		tpl.Set("id", id);
		
		std::string str_criteria = Trim(descr.dn);
		if(descr.min) str_criteria += ", Min: " + HumanReadable(descr.min);
		if(descr.max && descr.max != INFINITY) 
			str_criteria += ", Max: " + HumanReadable(descr.max);
		tpl.Set("criteria", str_criteria);
		
		//row.Add(html::Link("/srch?show=" + itos(id), str_criteria, html::LEFT));
		//Separate(row);		
		
		//if(stat.active) tpl_row.Set("time", 0);
		//else tpl_row.Set("time", 0);
	
		tpl.Set("hits", stat.hits);
		tpl.Set("active", stat.active);
		//row.Add(RightCell(itos(stat.hits))); Separate(row);
	
		
//		if(stat.active) tpl_row.Set("status", "Active");
//		else tpl_row.Set("status", "Finished");
		tpl.Set("id", id);
		
/*		html::Cell cell;
			cell.align = html::CENTER;
		if(stat.active) tpl_row.Append("commands", MakeLink("/srch?stop=" + itos(id), "stop"));
		else tpl_row.Append("commands", MakeLink("/srch?resume=" + itos(id), "resume"));
		tpl_row.Append("commands", "&nbsp;&nbsp;");
		tpl_row.Append("commands", MakeLink("/srch?del=" + itos(id), "remove"));
		
		
		tpl_searches.Append("items", tpl_row);*/
	}
	
	return tpl.Get();
	
	
/*	html::Container cnt;
	
	std::set<ID> ids;
	search_manager.GetSearches(ids);
	
	cnt.Add(html::Header("Searches (" + itos(ids.size()) + ")", 3, html::CENTER));

	html::Table tbl = FancyTable();
	tbl.width = "100%";
	html::Row row;

	row.Add(LeftCell("Criteria", true)); Separate(row);
	row.Add(CenterCell("Duration", true)); Separate(row);
	row.Add(RightCell("Results", true)); Separate(row);
	row.Add(CenterCell("Activity", true)); Separate(row);
	row.Add(CenterCell("Commands", true));

	tbl.Add(row);
	row.Clear();	
	SearchDescriptor descr;
	SearchStatus stat;
	for(std::set<ID>::iterator i = ids.begin(); i != ids.end(); i++) {
		ID id = *i;
		if(!search_manager.GetSearch(id, &descr, &stat, 0)) continue;
		
		std::string str_criteria = Trim(descr.dn);
		if(descr.min) str_criteria += ", Min: " + HumanReadable(descr.min);
		if(descr.max && descr.max != INFINITY) 
			str_criteria += ", Max: " + HumanReadable(descr.max);
	
		row.Add(html::Link("/srch?show=" + itos(id), str_criteria, html::LEFT));
		Separate(row);		
		
		if(stat.active) row.Add(CenterCell(itos(time(0) - stat.time_start)));
		else row.Add(CenterCell(itos(stat.time_stop - stat.time_start)));
		Separate(row);
	
		row.Add(RightCell(itos(stat.hits))); Separate(row);
	
		if(stat.active) row.Add(CenterCell("Active"));
		else row.Add(CenterCell("Finished"));
			Separate(row);
	
	//AddString("<TD align = center>");
		html::Cell cell;
			cell.align = html::CENTER;
		if(stat.active) cell.Add(html::Link("/srch?stop=" + itos(id), "stop"));
		else cell.Add(html::Link("/srch?resume=" + itos(id), "resume"));
		cell.Add("&nbsp;&nbsp;");
		cell.Add(html::Link("/srch?del=" + itos(id), "remove"));
		row.Add(cell);
	
		tbl.Add(row);
		
		row.Clear();
	}
	
	cnt.Add(tbl);
	
	return cnt.Get();
	*/
}


void MakeResultGroups(const SearchResults& results, ResultGroups& groups)
{
	//only for SHA1 now
	typedef std::map <HashSHA1, SearchResultGroup> HashGroups;
	HashGroups hash_groups;
	for(SearchResults::const_iterator i = results.begin(); i != results.end(); i++) {
		if(i->hit.sha1.IsEmpty()) continue;
		HashGroups::iterator it_gr = hash_groups.find(i->hit.sha1);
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
	
	for(HashGroups::iterator i = hash_groups.begin(); i != hash_groups.end(); i++) 
		groups.insert(std::pair<int, SearchResultGroup> (i->second.sources, i->second));
	
}

std::string HtmlSearchResults(ID id)
{
	Template tpl("results.tpl");
	
	SearchResults results;
	if(!search_manager.GetUserSearch(id, 0, 0, &results)) return "Bad search ID";
	
	ResultGroups groups;
	MakeResultGroups(results, groups);
	
/*	html::Table tbl = FancyTable();
	tbl.spacing = "0";
	tbl.width = "100%";
	tbl.border = "0";
	html::Row row;
		
	row.Add(LeftCell("Name", true)); Separate(row);
	row.Add(RightCell("Size", true)); Separate(row);
	row.Add(RightCell("Sources", true));
		
	tbl.Add(row);
	row.Clear();
*/	
	Template group("resultsgroup.tpl");
	for(ResultGroups::reverse_iterator i = groups.rbegin(); i != groups.rend(); i++) {
		group.ClearValues();
		//row.Add(html::Link("/dl?srch=" + itos(id) + "&id=" + itos(i->second.id), 
		//			AdaptString(i->second.hit.dn), html::LEFT));
		html::Container cnt;
//		cnt.Add(html::Link("/dl?srch=" + itos(id) + "&id=" + itos(i->second.id), 
//					AdaptString(i->second.hit.dn), html::LEFT));
//		html::Table t;
		for(std::map<std::string, ID>::iterator itn = i->second.names.begin(); itn != i->second.names.end(); itn++) {
			assert(!itn->first.empty());
			assert(!AdaptString(itn->first).empty());
			group.Set("sid", id);
			group.Set("rid", itn->second);
			group.Set("name", AdaptString(itn->first));
			//cnt.Add(html::Link("/dl?srch=" + itos(id) + "&id=" + itos(itn->second), 
			//		AdaptString(itn->first), html::LEFT, "status"));
			
		}
		tpl.Set("name", group);
		tpl.Set("size", HumanReadable(i->second.hit.size));
		tpl.Set("sources", i->first);
/*		row.Add(cnt.Get());
		
		Separate(row);
			
		row.Add(RightCell(HumanReadable(i->second.hit.size))); Separate(row);
				
		row.Add(RightCell(itos(i->first)));
			
		tbl.Add(row);
		row.Clear();*/
	}
		
	return tpl.Get();
}

void Template::Set(const std::string& text_)
{
	lines.clear();
	lines.push_back(text_);
}

bool Template::LoadChain(const std::string& name, int deep)
{
	if(deep > MAX_DEEP) return false;
	
	std::ifstream f((root_dir + name).c_str());
	if(!f.good()) return false;
	
	std::string line;
	while(std::getline(f, line)) {
		line = Trim(line);
		if(LeftMatch(line, "#include ")) {
			if(!LoadChain(Trim(line.substr(line.find(' '))), deep + 1)) {
				line = "Error: " + line;
				break;
			}
		}
		else lines.push_back(line);
	}
	
	return true;
	
	
}

void Template::SetRootDir(const std::string& dir)
{
	root_dir = dir + "/";
}

bool Template::Load(const std::string& fname)
{
	return LoadChain(fname);
/*	std::ifstream f(fname.c_str());
	std::string line;
	
	tpl = "";
	
	if(!f) return false;
	while(std::getline(f, line)) {
		std::string tag;
		std::string::size_type pos = 0;
		while((pos = GetNextTag(line, pos, tag)) != std::string::npos) {
			if(ToLower(tag).find("tpl:") != std::string::npos) {
				Template t;
				if(t.Load(tag.substr(tag.find(":") + 1)))
					line.replace(pos, 4 + tag.size(), t.tpl);
			}
			pos++;
		}
		
		tpl += line + "\n";
		if(tpl.size() > max_size) {
			  tpl.clear();
			  return false;
		}
	}
	
	return true;
	*/
}

void Template::Set(const std::string& key, const std::string& value)
{
	values[key].push_back(value);
}

void Template::Set(const std::string& key, int value)
{
	Set(key, itos(value));
}

void Template::Set(const std::string& key, const Template& tpl)
{
	Set(key, tpl.Get());
}

void Template::Append(const std::string& key, const std::string& value)
{
//	values[key] += value;
}

void Template::Append(const std::string& key, const Template& tpl)
{
	
//	Append(key, tpl.Get());
}

void Template::ClearValues()
{
	values.clear();
}

std::string Template::OnLine(const std::string& str) const
{

	std::string out;
	std::string::size_type offset = 0;
	while(offset < str.size()) {
		std::string::size_type pos = str.find("$", offset);
		
		if(pos == std::string::npos || pos + 1 == str.size()) {
			out += str.substr(offset);
			break;
		}
		
		if(pos > offset) out += str.substr(offset, pos - offset);
		
		//go to the end of var
		int i;
		for(i = pos + 1; i < str.size() && (str[i] == '_' || isalnum(str[i])); i++);
		
		std::string name = str.substr(pos + 1, i - pos - 1);
		
		if(i < str.size() && str[i] == ' ') i++; //if we are on space, let's eat one
		
		offset = i;
		
		//substituting
		if(name == "FANCY") {
			out += color.Get();
		}
		else {
			out += GetValue(name);
			//std::string val;
			//GetValue(name, val);
			//out += val;
		}
	}
	return out;
}

/*std::string Template::ReadBlock(std::stringstream& s, const std::string& begin, const std::string& end) const
{
	std::string line;
	std::string block;
	int balance = 1;
	
	while(getline(s, line)) {
		line = Trim(line);
		if(LeftMatch(line, begin)) balance++;
		else if(LeftMatch(line, end)) {
			balance--;
			if(balance == 0) break;
		}
		block += line + '\n';
	}
	
	return balance ? begin + " without " + end : block;
}*/

/*std::string Template::OnForeach(std::stringstream& s) const
{
	
	int old_index = for_index;
	Status old_status = status;
	std::string block = ReadBlock(s, "#foreach", "#endfor");
	std::string out;
	status = GOOD;
	while(status == GOOD) {
		std::cout << for_index << std::endl;
		std::string tmp = OnText(block);
		if(status == GOOD || status == END_OF_ARRAY) out += tmp + '\n';
		for_index++;
	}
	for_index = old_index;
	status = old_status;
	return out;
	
}*/

std::string Template::GetValue(const std::string& key) const
{
	std::map <std::string, Val>::const_iterator v = values.find(key);
	if(v == values.end() || array_index >= v->second.size())
		throw bad_expression(key, "Out of range");
	
	if(array_index == v->second.size() - 1) end_of_array = true;
	return v->second[array_index];
		
/*	if(v != values.end()) {
		if(array_index < v->second.size()){
			if(array_index == v->second.size() - 1) end_of_array = true;
			return v->second[array_index];
		}
		else {
			throw out_of_range();
//			val = "Error. Out of range: " + key;
//			end_of_array = true;
//			return false;
		}
		
	}
	else {
			throw out_of_range();
		//val = "Error. Not defined: " + key;
//		end_of_array = true;
	}
*/	
}

/*std::string Template::OnIf(std::stringstream& s, const std::string& str) const
{
//if $var
//if $var = val
	std::string block_if;
	std::string block_else;
	std::string line;
	int balance = 1;
	bool flag_if = true;
	while(std::getline(s, line)) {
		line = Trim(line);
		if(line == "#endif") balance--;
		else if(LeftMatch(line, "#if")) balance++;
		else if(line == "#else") {
			flag_if = false;
			continue;
		}
		if(balance == 0) break;
		if(flag_if) block_if += line + '\n';
		else block_else += line + '\n';
	}
	
	std::string::size_type eq = str.find('=');
	std::string::size_type var_pos = str.find('$');
	if(str.size() < 6 || eq == std::string::npos || var_pos >= eq) return "Expression: " + str;
	std::string var = Trim(str.substr(var_pos + 1, eq - var_pos - 1));
	std::string val = Trim(str.substr(eq + 1));
	if(var.empty() || val.empty()) return "Expression: " + str;
	
	std::string tmp;
	if(GetValue(var, tmp)) {
		if(tmp == val)	return OnText(block_if);
		else return OnText(block_else);
	}
	else return "unknown identifier: " + str;
}
*/
/*std::string Template::OnText(const std::string& str) const
{
	std::string out;
	std::stringstream s(str);
	std::string line;
	while(std::getline(s, line)) {
		line = Trim(line);
		if(line == "#foreach") out += OnForeach(s);
		else if(LeftMatch(line, "#if")) out += OnIf(s, line);
		else if(line == "#fancy" || line == "#fancy dark") color.Reset(true);
		else if(line == "#fancy light") color.Reset(false);
		else out += OnLine(line);
		if(status == ARRAY_RANGE) 
			return "Error: out of range. " + line + '\n';
		
		out += '\n';
	}
	return out;
}*/

bool Template::Evaluate(std::string expr) const
{
	//Forms:
	//#var
	//#var @ val:=const
	
	std::string var, val, op, varval;
	std::string::size_type i = 0, offset = 0;
	expr = Trim(expr);
	while(i < expr.size() && (isalnum(expr[i]) || expr[i] == '_' || expr[i] == '$')) i++;
	if(i < 2) throw bad_expression(expr, "Error");
	var = expr.substr(1, i-1);
	while(i < expr.size() && expr[i] == ' ') i++; //spaces eater;
	offset = i;
	while(i < expr.size() && !(isalnum(expr[i]) || expr[i] == ' ' || expr[i] == '_')) i++;
	if(offset != expr.size()) op = expr.substr(offset, i - offset);
	while(i < expr.size() && expr[i] == ' ') i++; //spaces eater;
	if(i < expr.size()) val = expr.substr(i);
	
	
	if(var.empty())
		throw bad_expression(expr, varval);
	varval = GetValue(var);
	
	if(op.empty() && val.empty()) { //bool evaluation
		val = GetValue(var);
		return !val.empty() && val != "0";
/*		if(GetValue(var, val)) {
		}
		else throw bad_expression(expr, val);*/
	}
	else {
		if(op.empty() || val.empty()) throw bad_expression(expr, "Missing operator or right-hand operand");
		if(op == "=") return varval == val;
		else if(op == "!=") return varval != val;
		else throw bad_expression(expr, "Bad operator");
	}
	return false;
}

std::string Template::Get() const
{
	const int no_for = -1;
	std::string out;
	int for_index = no_for;
	array_index = 0;
	std::string for_buf;
	for(int i = 0; i < lines.size(); i++) {
		const std::string& line = lines[i];
		try{
		if(line == "#foreach"){
			if(for_index == no_for) {
				//end_of_array = false;
				array_index = 0;
				for_index = i;
				for_buf.clear();
			}
			else {
				out += "Error: nested #foreach. Line: " + itos(i) + '\n';
			}
		}
		else if(line == "#endfor") {
			out += for_buf;
			for_buf.clear();
			array_index++;
			i = for_index;
/*			if(!end_of_array) {
				i = for_index;
				array_index++;
			}
			else {
				for_index = no_for;
				array_index = 0;
				out += for_buf;
			}
			*/
		}
		else if(LeftMatch(line, "#if") || LeftMatch(line, "#else")) {
			if(LeftMatch(line, "#if") && Evaluate(line.substr(3))) continue; //Go into IF
			
			int balance = 0;
			i++;
			for(; i < lines.size(); i++) {
				if(LeftMatch(lines[i], "#if")) balance++;
				else if (lines[i] == "#endif") {
					if(balance == 0) break;
					balance--;
				}
				else if (lines[i] == "#else" && balance == 0)
					break;
			}
		}
		else if(line == "#fancy" || line == "#fancy dark") color.Reset(true);
		else if(line == "#fancy light") color.Reset(false);
		else if(line == "#endif") continue;
		else {
			if(for_index == no_for) out += OnLine(line);
			else for_buf += OnLine(line);
		}
		//if(status == ARRAY_RANGE) 
		//	return "Error: out of range. " + line + '\n';
		
		out += '\n';		
		}
		catch (bad_expression reason) {
			//if in for, go to endfor, else return
			if(for_index != no_for) {
				while(i < lines.size() && lines[i] != "#endfor") i++;
				array_index = 0;
				for_index = no_for;
			}
			else {
				return reason.msg + " Line: " + line;
			}
		}
	}
	return out;
/*	std::string out;
	std::stringstream s(text);
	std::string line;
	int lnum = 0;
	while(std::getline(s, line)) {
		for_index = 0;
		line = Trim(line);
		++lnum;
		if(line == "#foreach") {
			std::string for_block;
			while(std::getline(s, line)) {
				line = Trim(line);
				++lnum;
				if(line  == "#endfor") break;
				for_block += line + '\n';
			}
			do {
				std::string tmp = OnText(for_block);
				for_index++;
				if(status == GOOD || status == END_OF_ARRAY)
					out += tmp;
			}while(status == GOOD);
		}
		else if(line == "#fancy" || line == "#fancy dark")
			color.Reset(true);
		else if(line == "#fancy light")
			color.Reset(false);
		else {
			out += OnText(line);
			//std::string tmp;
			
			//if(OnText(line, tmp)) out += tmp;
			//else out += "error processing line: " + itos(lnum) + '\n';
		}
	}
	return out;*/
}	
/*	const std::string str_begin = "##";
	const std::string str_end = 	"##";
	std::string ret = tpl;
	
	std::string::size_type pos_begin = ret.find(str_begin);
	//while str_being found
	while(pos_begin != std::string::npos) {
		std::string::size_type pos_end = ret.find(str_end, pos_begin + 1);
		if(pos_end == std::string::npos) break; //no str_end
		
		int len_begin = str_begin.size();
		int len_end = str_end.size();
		//extract content of tag
		const std::string str_tag = ret.substr(pos_begin + len_begin, pos_end - pos_begin - len_begin);
	
		std::string content;
		//look for this tag in local values
		std::map<std::string, std::string>::const_iterator it_local = values.find(ToLower(str_tag));
		if(it_local == values.end()) {
			OnTag(str_tag, content);
		}
		else 
			content = it_local->second; //found in local
		
		ret.replace(pos_begin, pos_end - pos_begin + len_end, content);
		
		pos_begin = ret.find(str_begin, pos_begin + 1);
	}
	
	return ret;*/

	
/*Template GetTemplate(const std::string& str)
{
	std::map<std::string, Template>::iterator i = templates.find(ToLower(str));
	if(i != templates.end()) return i->second;
	else {
		verbose.Fixme("Can't find web template " + ToUpper(str));
		return Template("FIXME: no template " + str);
	}
}*/

Template::Template(const std::string& fname)
{
	if(!Load(fname))
		Set("Failed to load template: " + fname);
}

/*void LoadTemplates()
{
	assert(0);
	std::set<std::string> files;
	FindFiles("webui", files, false, 0);
	for(std::set<std::string>::iterator i = files.begin(); i != files.end(); i++) {
		std::string::size_type pos = i->find(".tpl");
		if(pos + 4 == i->size()) { //pos+4 to ensure that string ends with .tpl
			Template tpl;
			if(tpl.Load(*i)) {
				std::string fname = i->substr(0, pos);
				if(fname.find("/")) fname.erase(0, fname.find_last_of("/") + 1);
				templates[ToLower(fname)] = tpl;
				verbose.Print("Loaded web template: " + *i);
			}
		}
	}
}*/

/*Template Template::SubTpl(const std::string& name)
{
	Template tpl;
	std::map <std::string, std::string>::const_iterator v = defs.find(name);
	if(v != defs.end()) 
		tpl.Set(v->second);
	
	return tpl;
}*/
