/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2009  Andrey Stroganov <savthe@gmail.com>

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

#ifndef UICATEGORIES_HPP
#define UICATEGORIES_HPP

#include <sstream>
#include <vector>
#include <algorithm>

#include <boost/algorithm/string.hpp>
#include <boost/shared_ptr.hpp>

#include "ui/template.hpp"
#include "ui/tag.hpp"
#include "ui/error.hpp"
#include "system.hpp"
#include "g2net.hpp"
#include "g2node.hpp"
#include "g2handshake.hpp"
#include "identity.hpp"
#include "downloadmanager.hpp"
#include "uploadmanager.hpp"
#include "trafmanager.hpp"
#include "searchmanager.hpp"
#include "foreach.hpp"
#include "uitools.hpp"
#include "updateswatch.hpp"
#include "uicomparers.hpp"
#include "history.hpp"
#include "downloader.hpp"
#include "download.hpp"
#include "filesystem.hpp"
#include "uploadmanager.hpp"
#include "uploader.hpp"
#include "url.hpp"
#include "settings.hpp"
#include "sharemanager.hpp"
#include <iostream>

	/*
namespace Categories {

struct Query
{
	Query(): pTpl(0), page(0) {}

	Template* pTpl;
	std::string paging;
	int page;
};

class Category
{
public:
	Category(const std::string& name, Template& tpl): name_(name), tpl_(tpl) {}
	virtual ~Base() {}
	std::string Name() const { return name_; }
	virtual void Apply(const Query&) = 0;
protected:
	template <typename T>
	void Put(const std::string& var, const T& val)
	{
		tpl_.Put(name_ + "_" + var, val);
	}

private:
	std::string name_;
	Template& tpl_;
};

template <typename Details>
class Status: public Category
{
public:
	Status(Template& tpl): Category("status", tpl) {}
	void Apply(const Query& q)
	{
		Put("full_name", Ident::fullname);
		Put("total_downloads", System::GetDownloadMgr()->Count());
		Put("total_uploads", System::GetUploadMgr()->Count());
		Put("total_searches", System::GetSearchMgr()->CountUserSearches());
		Put("hr_avr_bw_in", Ui::HumanReadable(System::GetTraffIn()->Usage()));
		Put("hr_avr_bw_out", Ui::HumanReadable(System::GetTraffOut()->Usage()));
		Put("firewalled", (System::IsFirewalled() ? "yes" : "no"));
	}
};


template <typename Details>
class Base
{
public:
	void Apply(const Command& cmd, Template& tpl, const std::string& query)
protected:
private:
};

*/
/*
template <typename Details>
class Categories
{
public:
	static void Apply(const Command& cmd, Template& tpl)
	{
		for(Template::Iterator i = tpl.Begin(); i != tpl.End(); ++i)
		{
			const std::string line = boost::trim_copy(boost::to_lower_copy(*i));
			if(boost::istarts_with(line, "#category"))
			{
				Categories c(cmd, tpl, line);
			}
		}
	}

private:
	Template& tpl_;
	std::string category_;
	std::string paging_;
	int page_;
	
	Categories();
	Categories& operator=(const Categories&);

	Categories(const Command& cmd, Template& tpl, const std::string& query):
		tpl_(tpl)
	{
		TranslateQuery(cmd, query);
		Run();
	}

	
	void TranslateQuery(const Command& cmd, const std::string& query)
	{
		enum Expect {INIT, NAME, PARAM, PAGING};
		std::stringstream ss(query);
		Expect e = INIT;
		std::string w;
		while (ss >> w)
		{
			switch (e)
			{
				case INIT: 
					if(!boost::iequals(w, "#category"))
						throw Unhandled("Bad category query: " + query);
					e = NAME;
					break;
				case NAME:
					category_ = boost::to_lower_copy(w);
					e = PARAM;
					break;
				case PARAM:
					if(boost::iequals(w, "PAGING")) e = PAGING;
					break;
				case PAGING:
					paging_ = w;
					if(cmd.Has(w)) page_ = cmd.Get<int>(w);
					break;
				default: throw Unhandled("Unexpected category parameter: " + w);
			}
		}
	}





	void Run()
	{
		if(category_ == "status") CatStatus();
		else if(category_ == "neighbors") CatNeighbors();
		else if(category_ == "updates") CatUpdates();
		else if(category_ == "downloads") CatDownloads();
		else if(category_ == "uploads") CatUploads();
		else if(category_ == "searches") CatSearches();
		else if(category_ == "incoming") CatIncoming();
		else if(category_ == "settings") CatSettings();
		else if(category_ == "log") CatLog();
		else if(category_ == "share") CatShare();
		else throw Unhandled("Unknown category: " + category_);
	}

	template <typename T>
	void Put(const std::string& var, const T& val)
	{
		tpl_.Put(category_ + "_" + var, val);
	}
};
*/

template <typename Details>
struct UiCategories
{
	typedef boost::shared_ptr<Search::Searcher> SearcherPtr;
	static void PutStatus(Ui::Template& t)
	{
		t.Put("full_name", Ident::fullname);
		t.Put("total_downloads", System::GetDownloadMgr()->Count());
		t.Put("total_uploads", System::GetUploadMgr()->Count());
		t.Put("total_searches", System::GetSearchMgr()->CountUserSearches());
		t.Put("hr_avr_bw_in", Ui::HumanReadable(System::GetTraffIn()->Usage()));
		t.Put("hr_avr_bw_out", Ui::HumanReadable(System::GetTraffOut()->Usage()));
		t.Put("firewalled", (System::IsFirewalled() ? "yes" : "no"));
	}

	static void PutNeighbors(Ui::Template& t)
	{
		int counter = 0;

		typedef boost::shared_ptr<G2Node> NodePtr;
		typedef std::vector < NodePtr > Hubs;
		Hubs hubs;
		System::GetNetwork()->CopyHubs(std::back_inserter(hubs));
		foreach(NodePtr p, hubs)
		{
			t.Put("num", ++counter);
			t.Put("address", p->Info().endpoint.ToString());
			t.Put("status", "connected");
		}
	
		typedef boost::shared_ptr<G2Handshake> HandshakePtr;
		typedef std::vector < HandshakePtr > Handshakes;
		Handshakes handshakes;
		System::GetNetwork()->CopyHandshakes(std::back_inserter(handshakes));
		foreach(HandshakePtr p, handshakes)
		{
			t.Put("num", ++counter);
			t.Put("address", p->GetEndpoint().ToString());
			if(p->Connecting()) t.Put("status", "connecting");
			else t.Put("status", "handshaking");
		}
	}

	static void PutUpdates(Ui::Template& t)
	{
		const UpdatesWatch* pUpdate = System::GetUpdatesWatch();
		if(pUpdate->NewVersion())
		{
			t.Put("version", pUpdate->Tag());
			t.Put("vlink", pUpdate->Link());
			std::string comments = pUpdate->Text();
			boost::replace_all(comments, "\n", "<br>");
			t.Put("vcomments", comments);
		}
	}

	static void PutDownloads(Ui::Template& t)
	{
		Ui::Template tplDlrs = Details::LoadTemplate("downloaders.tpl");

		std::vector<DownloadPtr> dls;
		System::GetDownloadMgr()->Dump(std::back_inserter(dls));
		Ui::Comparers::Download comparer(Details::GetSortOption(Ui::Tags::adl));
		std::sort(dls.begin(), dls.end(), comparer);

		t.Put("expand_downloads", Details::ExpandDownloads() ? "yes" : "no");

		t.Put("total_downloads", dls.size());
		for(uint i = 0; i < dls.size(); ++i)
		{
			DownloadPtr p = dls[i];
			Share::FileInfo inf = p->GetFileInfo().Info();
	
			t.Put("download_name", Ui::AdaptString(inf.name));
			t.Put("download_size", Ui::HumanReadable(inf.size));
			t.Put("download_rate", Ui::HumanReadable(p->AvrRate()));
			t.Put("sources", p->CountSources());
			t.Put("active_sources", p->CountDownloaders());
			t.Put("progress", Ui::Progress(p->GetFileMap()->CountBytes(Integrity::FULL | Integrity::VALID), p->GetFileMap()->CountBytes()));
			t.Put("download_id", inf.partial);
			t.Put("priority", int(p->Priority()));
			t.Put("dl_paused", p->Status() == Download::PAUSE);

			switch(p->Status())
			{
				case Download::TRANSFER: t.Put("status", "transfer"); break; 
				case Download::HASH: t.Put("status", "hash"); break; 
				case Download::MOVE: t.Put("status", "move"); break; 
				case Download::PAUSE: t.Put("status", "paused"); break; 
				case Download::STOP: t.Put("status", "queued"); break; 
				case Download::ERROR: t.Put("status", "error"); break; 
				default: assert(!"can't be here");
			}

			if( !Details::ExpandDownloads() ) 
			{
				t.Put("downloaders", "");
				continue;
			}
	
			tplDlrs.ClearValues();
			typedef boost::shared_ptr <Downloader> DownloaderPtr;
			std::vector< DownloaderPtr > downloaders;
			p->Dump(std::back_inserter(downloaders));
	
			foreach(DownloaderPtr pDlr, downloaders)
			{
				Ui::Template& tt = tplDlrs;
				tt.Put("address", pDlr->HostInfo()->endpoint.ToString());
				tt.Put("pushed", pDlr->Pushed());
				
				switch (pDlr->Status()) 
				{
					case Downloader::IDLE: tt.Put("status", "idle"); break;
					case Downloader::ERROR: tt.Put("status", "error"); break;
					case Downloader::CONNECT: tt.Put("status", "connect"); break;
					case Downloader::TRANSFER: tt.Put("status", pDlr->Task() == Downloader::FETCH_FILE ? "file" : "tiger"); break;
					case Downloader::CHAT: tt.Put("status", "talking"); break;
					case Downloader::QUEUE: tt.Put("status", "queued"); break;
					case Downloader::CLOSED: tt.Put("status", "closed"); break;
				};
					
				tt.Put("left", Ui::RankedNumber(pDlr->GetRange().First(), "&nbsp;"));
				tt.Put("right", Ui::RankedNumber(pDlr->GetRange().Last(), "&nbsp;"));
				tt.Put("length", Ui::RankedNumber(pDlr->GetRange().Length(), "&nbsp;"));
				tt.Put("total", Ui::HumanReadable(pDlr->Received()));
				tt.Put("qnum", pDlr->QueuePos());
				tt.Put("qsize", pDlr->QueueTotal());;
				tt.Put("rate", Ui::HumanReadable(pDlr->AvrRate()));
			}

			t.Put("downloaders", tplDlrs);
		}

		foreach(const History::Download& d, System::GetHistory()->GetDownloads())
		{
			t.Put("recently_name", Ui::AdaptString(FileSystem::FileName(d.path)));
			t.Put("recently_type", Ui::FileType(d.path));
			t.Put("recently_size", Ui::HumanReadable(d.size));
		}
	}

	static void PutUploads(Ui::Template& t)
	{
		std::vector<Uploader::Ptr> ptrs;
		System::GetUploadMgr()->Dump(std::back_inserter(ptrs));
		t.Put("total_uploads", ptrs.size());
		for(unsigned i = 0; i < ptrs.size(); ++i)
		{
			Uploader::Ptr p = ptrs[i];
			Share::ManagedInfo inf = p->GetFileInfo();
			if(!inf.Lock()) continue;
	
			if(p->Status() != Uploader::QUEUED)
			{
				t.Put("a_name", Ui::AdaptString(inf.Name()));
				t.Put("a_size", Ui::HumanReadable(p->Sent()));
				t.Put("a_rate", p->AvrRate() / 1024);
				t.Put("a_address", p->Address().address.ToString());
				t.Put("a_nick", Url::Decode(p->Nick()));
				t.Put("a_type", Ui::FileType(inf.Name()));
				t.Put("a_client", Ui::AdaptString(p->ClientName()));
			}
			else
			{
				t.Put("q_name", Ui::AdaptString(inf.Name()));
				t.Put("q_address", p->Address().address.ToString());
				t.Put("q_nick", Url::Decode(p->Nick()));
				t.Put("q_type", Ui::FileType(inf.Name()));
				t.Put("q_client", Ui::AdaptString(p->ClientName()));
			}
		}

		file_offset_t sz = 0;
		unsigned n = 0;
		foreach(const History::Upload& u, System::GetHistory()->GetUploads())
		{
			sz += u.sent;
			++n;
	
			t.Put("h_name", Ui::AdaptString(FileSystem::FileName(u.path)));
			t.Put("h_size", Ui::HumanReadable(u.sent));
			t.Put("h_address", u.addr.address.ToString());
			t.Put("h_nick", Url::Decode(u.nick));
			t.Put("h_type", Ui::FileType(u.path));
			t.Put("h_client", Ui::AdaptString(u.client));
		}

		t.Put("total_history", n);
		t.Put("total_size", Ui::HumanReadable(sz));
	}

	static void PutSearches(Ui::Template& t)
	{
		typedef boost::shared_ptr<Search::Searcher> SearcherPtr;
		typedef std::list<SearcherPtr> SearchersType;
		SearchersType searchers;
		System::GetSearchMgr()->DumpSearchers(std::back_inserter(searchers));
		t.Put("total_searches", System::GetSearchMgr()->CountUserSearches());
	
		for(SearchersType::iterator i = searchers.begin(); i != searchers.end(); ++i)
		{
			SearcherPtr p = *i;
			if(p->GetID() == INVALID_ID) continue;
	
			Search::Criteria crit = p->GetCriteria();
			t.Put("id", p->GetID());
			std::stringstream s;
			s << Ui::NameFromCriteria(crit);
			if(crit.min) s << ", Min: " << Ui::HumanReadable(crit.min);
			if(crit.max) s << ", Max: " << Ui::HumanReadable(crit.max);
			t.Put("criteria", s.str());
	
			std::string exts;
			foreach(const std::string& s, crit.extensions) exts += s + " ";
			t.Put("extensions", exts);

			t.Put("hits", p->CountResults());
			t.Put("active", p->Rate());
		}
	}

	static void PutIncoming(Ui::Template& t)
	{
		std::vector<std::string> paths;

		FileSystem::ScanDirectory(System::GetSettings()->general.complete, std::back_inserter(paths), FileSystem::REGULAR_FILE, FileSystem::NOT_FOLLOW);

		unsigned n = 0;
		foreach(const std::string& s, paths)
		{
			++n;
			t.Put("name", Ui::AdaptString(FileSystem::FileName(s)));
			t.Put("size", Ui::HumanReadable(FileSystem::FileSize(s)));
			t.Put("type", Ui::FileType(s));
		}

		t.Put("total_files", n);
	}

	static void PutSettings(Ui::Template& t) 
	{
		Settings* p = System::GetSettings();
		t.Put("username", p->general.userName);
		t.Put("webuiport", p->webui.port);
		t.Put("wuipagelines", p->webui.pageLines);
		t.Put("logsize", p->general.logSize);
		
		std::string s;
		foreach(IpSegment seg, p->general.uisegments)
		{
			s += seg.First().ToString();
			if(seg.First() != seg.Last())
				s += "-" + seg.Last().ToString();
			s += "; ";
		}
		t.Put("remoteranges", s);
	
		t.Put("telnetport", p->telnet.port);
		t.Put("webuistyle", p->webui.style);
		t.Put("listenport", p->net.listenPort);
		switch(p->net.directAble)
		{
			case Settings::YES: s = "yes"; break;
			case Settings::NO: s = "no"; break;
			default: s = "auto"; break;
		}
		t.Put("directable", s);
		t.Put("max_bw_in_kb", p->net.maxBwIn / 1024);
		t.Put("max_bw_out_kb", p->net.maxBwOut / 1024);
		
		s.clear();
		foreach(const std::string& path, p->share.folders)
			s += path + "; ";
		t.Put("share", s);
		
		t.Put("complete", p->general.complete);
		t.Put("incomplete", p->general.incomplete);
		t.Put("maxhubs", p->net.maxHubs);
		t.Put("uploadsperhost", p->net.uploadsPerHost);
		t.Put("maxuploads", p->net.maxUploads);
		t.Put("queuesize", p->net.queueSize);
		t.Put("maxdownloads", p->net.maxDownloads);
		t.Put("maxfiles", p->net.maxFiles);
		t.Put("hashrate", p->share.hashRate);
	}

	static void PutLog(Ui::Template& t)
	{
		const unsigned MAX = 1000;
		const std::string log = System::LogFileName();

		std::ifstream f(log.c_str());
		if(!f.good()) throw std::runtime_error("Couldn't open log file: " + log);

		std::string s;
		std::list<std::string> lines;
		while(std::getline(f, s))
		{
			lines.push_back(s);
			if(lines.size() > MAX) lines.pop_front();
		}

		std::reverse(lines.begin(), lines.end());

		foreach(const std::string& msg, lines)
		{
			std::stringstream ss(msg);
			int level;
			std::string timestamp;
			std::string message;
			ss >> level >> timestamp;
			std::getline(ss, message);
			t.Put("level", level);
			t.Put("line", timestamp + " " + message);
		}

	}

	template <typename T>
	static T ArrangePage(T begin, T end, uint page)
	{
		const uint size = Details::LinesPerPage();
		T sbegin = begin;

		for(uint i = 0; i < page * size && sbegin != end; ++i) ++sbegin;
		if(sbegin == end) return sbegin;

		for(uint i = 0; i < size && sbegin != end; ++i)
		{
			std::swap(*begin, *sbegin);
			++begin;
			++sbegin;
		}

		return begin;
	}

	static uint CountPages(uint n)
	{
		const uint size = Details::LinesPerPage();

		return n % size == 0 ? n / size : n / size + 1;
	}

	template <typename T, typename Writer>
	static void WritePage(T begin, T end, uint page, Writer w)
	{
		const uint size = std::distance(begin, end);
		const uint pageSize = Details::LinesPerPage();
		const uint nstart = page * pageSize;
		const uint pagesCount = size % pageSize == 0 ? size / pageSize : size / pageSize + 1;
		if(nstart > size) return;
		std::advance(begin, nstart);
		
		w.Put("page_container_size", size);
		w.Put("page_current", page + 1);
		w.Put("page_total", size);
		for(uint i = 1; i <= pagesCount; ++i) w.Put("page_number", i);

		for(uint i = 0; i < pageSize && begin != end; ++i)
			w(*begin++);

		/*
		*/
	}

	static void PutShare(Ui::Template& t, uint page)
	{
		typedef std::vector<Share::ManagedInfo> ShareVec;
		ShareVec v;
		System::GetShareMgr()->Dump(std::back_inserter(v));
		Ui::Comparers::SharedFiles comparer(Details::GetSortOption(Ui::Tags::sfl));
		std::sort(v.begin(), v.end(), comparer);
		WritePage(v.begin(), v.end(), page, Ui::ShareWriter(t));
	}

	static void PutSearchResults(Ui::Template& t, ID id, uint page)
	{
		SearcherPtr pSearcher;
		pSearcher = System::GetSearchMgr()->Get(id);

		typedef std::vector<Search::Result> ResultsContainer;
		ResultsContainer results;
		pSearcher->DumpResults(std::back_inserter(results));

		Search::Criteria criteria = pSearcher->GetCriteria();
		t.Put("dn", Ui::NameFromCriteria(criteria));
		t.Put("id", id);

		if(criteria.min) t.Put("min", Ui::HumanReadable(criteria.min));
		if(criteria.max) t.Put("max", Ui::HumanReadable(criteria.max));
		t.Put("extensions", Ui::FormatExtensions(criteria.extensions.begin(), 
				criteria.extensions.end()));

		Ui::SRGroupContainer groups;
		Ui::CreateOrderedSRGroups(results.begin(), results.end(), groups, Details::GetSortOption(Ui::Tags::sres));

		if(results.empty()) return;

		Ui::Template tplGroup = Details::LoadTemplate("resultsgroup");
		WritePage(groups.begin(), groups.end(), page, Ui::SearchResultWriter(t, tplGroup, id));

	}

	static void PutDownloadInfo(Ui::Template& t, ID id)
	{
		DownloadPtr pdl = System::GetDownloadMgr()->Get(id);
		Share::FileInfo inf = pdl->GetFileInfo().Info();
	
		t.Put("id", inf.partial);
		t.Put("name", inf.name);
		t.Put("path", inf.path);
		t.Put("size", inf.size);
		t.Put("hrsize", Ui::HumanReadable(inf.size));
		t.Put("progress", Ui::Progress(pdl->GetFileMap()->CountBytes(Integrity::FULL | Integrity::VALID), pdl->GetFileMap()->CountBytes()));
		t.Put("downloaders", pdl->CountSources());
		t.Put("rate", Ui::HumanReadable(pdl->AvrRate()));
		t.Put("sha1", inf.sha1.Empty() ? "n/a" : inf.sha1.ToString());
		t.Put("ttr", inf.ttr.Empty() ? "n/a" : inf.ttr.ToString());
		t.Put("md5", inf.md5.Empty() ? "n/a" : inf.md5.ToString());
		t.Put("ed2k", inf.ed2k.Empty() ? "n/a" : inf.ed2k.ToString());
		t.Put("bp", (inf.sha1.Empty() || inf.ttr.Empty()) ? "n/a" : inf.sha1.ToString() + "." + inf.ttr.ToString());
		t.Put("tiger_min", inf.tigerTree.Empty() ? "n/a" : boost::lexical_cast<std::string>(inf.tigerTree.MinimalRange()));
	

		std::vector<FileRangeEx> ranges;
		pdl->GetFileMap()->Dump(std::back_inserter(ranges));
		foreach(FileRangeEx r, ranges)
		{
			uint percent = 100 * double(double(r.Length()) / inf.size);
			t.Put("chunk_size", percent);
			switch(r.Status())
			{
				case Integrity::EMPTY: t.Put("chunk_status", "empty"); break;
				case Integrity::FULL: t.Put("chunk_status", "full"); break;
				case Integrity::VALID: t.Put("chunk_status", "valid"); break;
				case Integrity::INVALID: t.Put("chunk_status", "invalid"); break;
				case Integrity::ACTIVE: t.Put("chunk_status", "active"); break;
				default: t.Put("chunk_status", "mixed");
			}
		}

		std::map<Integrity::Type, std::pair<uint, file_offset_t> > table;
		foreach(FileRangeEx r, ranges)
		{
			table[r.Status()].first++;
			table[r.Status()].second += r.Length();
		}

		t.Put("parts_empty", table[Integrity::EMPTY].first);
		t.Put("parts_empty_p", Ui::Progress(table[Integrity::EMPTY].second, inf.size));
		t.Put("parts_full", table[Integrity::FULL].first);
		t.Put("parts_full_p", Ui::Progress(table[Integrity::FULL].second, inf.size));
		t.Put("parts_valid", table[Integrity::VALID].first);
		t.Put("parts_valid_p", Ui::Progress(table[Integrity::VALID].second, inf.size));
		t.Put("parts_invalid", table[Integrity::INVALID].first);
		t.Put("parts_invalid_p", Ui::Progress(table[Integrity::INVALID].second, inf.size));
		t.Put("parts_active", table[Integrity::ACTIVE].first);
		t.Put("parts_active_p", Ui::Progress(table[Integrity::ACTIVE].second, inf.size));
	
		std::vector<SourceHostEx> sources;
		pdl->CopySources(std::back_inserter(sources));
		uint nsource = 0;
		foreach(const SourceHostEx& host, sources)
		{
			++nsource;
			t.Put("source_number", nsource);
			t.Put("source_endpoint", host.endpoint.ToString());
			t.Put("source_connections", host.connections);
			t.Put("source_max", host.maxConnections);
			const std::time_t after = 
				System::Now() < host.connectAfter ? 
				host.connectAfter - System::Now() : 0;
			t.Put("source_after", after);
			t.Put("source_nick", Url::Encode(host.nick));
		}
	}

};	

#endif //UICATEGORIES_HPP


