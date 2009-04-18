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

struct SearchResultGroup: public SearchResult {
	SearchResultGroup() {}
	SearchResultGroup(const SearchResult& res): SearchResult(res) {}
	int sources;
	std::map <std::string, ID> names;
};

typedef std::multimap <int, SearchResultGroup> ResultGroups;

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

std::string AdaptString(std::string str)
{
	const int max = 40;
	
	for(int i = 1; i < str.size(); i++) {
		if(i % max == 0 && str.size() - i > 5)
			str.insert(i, " "); 
	}
	
	return str;
}
std::string GetTemplate(const std::string& name)
{
	Template tpl(name);
	return tpl.Get();
}

std::string HtmlHome()
{
	Template home("home.tpl");
	home.Set("full_name", sharelin_full_name);
	home.Set("total_downloads", download_manager.CountDownloads());
	home.Set("total_uploads", upload_manager.CountUploads());
	home.Set("total_searches", search_manager.CountUserSearches());
	home.Set("hr_avr_bw_in", HumanReadable(traf_manager.GetAvrIn()));
	home.Set("hr_avr_bw_out", HumanReadable(traf_manager.GetAvrOut()));

	std::vector <G2NodeInfo> inf(net_manager.GetNeighborsInfo());
	
	for(int i = 0; i < inf.size(); i++) {
		home.Set("num", i + 1);
		home.Set("address", AddrToStr(inf[i].node_info.address));
		
		if(inf[i].g2mode) home.Set("status", "connected");
		else if(inf[i].connecting) home.Set("status", "connecting");
		else if(inf[i].handshaking) home.Set("status", "handshaking");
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
	}

	return tpl.Get();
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
			case DownloaderInfo::CONNECTING: stask = "Connecting"; break;
			case DownloaderInfo::CLOSING: stask = "Closing connection"; break;
			case DownloaderInfo::TIGER: stask = "Getting tiger tree"; break;
			case DownloaderInfo::FILE:
				stask = AdaptString(inf.file_name);
				if( !inf.queue_pos && !inf.queue_total) 
					stask += " (" + itos64(inf.offset) + "-" + itos64(inf.offset + inf.length - 1) + ")";
			break;
		};
		tpl.Set("task", stask);
	
		if(inf.queue_pos || inf.queue_total) {
			std::string squeue;
			squeue += "<nobr>Q " + itos(inf.queue_pos) + " of " + itos(inf.queue_total) + "<nobr>";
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
	
	int64 chunks = inf.chunks.size();
	tpl.Set("chunks", chunks);
	tpl.Set("chunk_size", CHUNK_SIZE);
	
	const int max_in_row = 100;
	const int max_rows = 16;
	const int total_blocks = max_in_row * max_rows;
	int chunks_per_block = chunks > total_blocks ? chunks / total_blocks + 1 : 1;
	int chunks_in_row = 0;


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
		
		if(chunks_in_row == 0) 
			smap += "<td align = right><b>" + RankedNumber(i * CHUNK_SIZE) + "</b>&nbsp;&nbsp</td>";
		
		smap += "<td bgcolor = " + color + " width = 5></td>";
		
		chunks_in_row++;
		
		if(chunks_in_row == max_in_row) {
			smap += "</tr><tr>";
			chunks_in_row = 0;
		}
		
	}
	if(chunks_in_row) {
		for(int i = chunks_in_row; i < max_in_row; i++) {
			smap += "<td bgcolor = #FFFFF></td>";
		}
	}
	
	smap += "</tr></table>";
	
	tpl.Set("map", smap);
	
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
		
		tpl.Set("hits", stat.hits);
		tpl.Set("active", stat.active);
		tpl.Set("id", id);
	}
	
	return tpl.Get();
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
	
	Template group("resultsgroup.tpl");
	for(ResultGroups::reverse_iterator i = groups.rbegin(); i != groups.rend(); i++) {
		group.ClearValues();
		
		for(std::map<std::string, ID>::iterator itn = i->second.names.begin(); itn != i->second.names.end(); itn++) {
			assert(!itn->first.empty());
			assert(!AdaptString(itn->first).empty());
			group.Set("sid", id);
			group.Set("rid", itn->second);
			group.Set("name", AdaptString(itn->first));
			
		}
		
		tpl.Set("name", group);
		tpl.Set("size", HumanReadable(i->second.hit.size));
		tpl.Set("sources", i->first);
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
		}
	}
	return out;
}

std::string Template::GetValue(const std::string& key) const
{
	std::map <std::string, Val>::const_iterator v = values.find(key);
	if(v == values.end() || array_index >= v->second.size())
		throw bad_expression(key, "Out of range");
	
//	if(array_index == v->second.size() - 1) end_of_array = true;
	return v->second[array_index];
		
}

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
}	

Template::Template(const std::string& fname)
{
	if(!Load(fname))
		Set("Failed to load template: " + fname);
}

