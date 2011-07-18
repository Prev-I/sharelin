/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2010  Andrey Stroganov <savthe@gmail.com>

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

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>

#include "defaultreactor.hpp"
#include "app.hpp"
#include "system.hpp"
#include "downloadmanager.hpp"
#include "searchmanager.hpp"
#include "trafmanager.hpp"
#include "g2net.hpp"
#include "uploadmanager.hpp"
#include "uitools.hpp"
#include "foreach.hpp"
#include "g2node.hpp"
#include "g2handshake.hpp"
#include "updateswatch.hpp"
#include "uicomparers.hpp"
#include "download.hpp"
#include "history.hpp"
#include "downloader.hpp"
#include "filesystem.hpp"
#include "url.hpp"
#include "settings.hpp"
#include "sharemanager.hpp"
#include <stdexcept>
#include "downloadrequest.hpp"
#include "log.hpp"

#include "ui/srgroup.hpp"
#include "ui/tag.hpp"

using namespace Ui;
using boost::istarts_with;
using boost::lexical_cast;
using FileSystem::Unlink;

DefaultReactor::DefaultReactor()
{
	InitSortOption(Ui::Tags::sres, Ui::Tags::sources, false);
}

void DefaultReactor::ProcessQuery()
{
	switch(CurrentQuery().GetType())
	{
		case Tags::dls:
		{
			SelectTemplate("downloads");
			QDownloads();
			break;
		}
		case Tags::ups:
		{
			SelectTemplate("uploads");
			QUploads();
			break;
		}
		case Tags::srs:
		{
			SelectTemplate("searches");
			QSearches();
			break;
		}
		case Tags::incoming:
		{
			SelectTemplate("incoming");
			QIncoming();
			break;
		}
		case Tags::settings:
		{
			SelectTemplate("settings");
			QSettings();
			break;
		}
		case Tags::log:
		{
			SelectTemplate("log");
			QLog();
			break;
		}
		case Tags::share:
		{
			SelectTemplate("share");
			QShare();
			break;
		}
		case Tags::sr:
		{
			SelectTemplate("status");
			QNewSearch();
			break;
		}
		case Tags::srstop:
		{
			SelectTemplate("status");
			QStopSearch();
			break;
		}
		case Tags::srresume:
		{
			SelectTemplate("status");
			QResumeSearch();
			break;
		}
		case Tags::srdel:
		{
			SelectTemplate("status");
			QRemoveSearch();
			break;
		}
		case Tags::srshow:
		{
			SelectTemplate("results");
			QSearchResults();
			break;
		}
		case Tags::dlinfo:
		{
			SelectTemplate("dlinfo");
			QDownloadInfo();
			break;
		}
		case Tags::dlstop:
		{
			SelectTemplate("status");
			QStopDownload();
			break;
		}
		case Tags::dlresume:
		{
			SelectTemplate("status");
			QResumeDownload();
			break;
		}
		case Tags::dldel:
		{
			SelectTemplate("status");
			QRemoveDownload();
			break;
		}
		case Tags::dlpri:
		{
			SelectTemplate("status");
			QDownloadPriority();
			break;
		}
		case Tags::dl:
		{
			SelectTemplate("status");
			QDownloadCreate();
			break;
		}
		case Tags::set:
		{
			SelectTemplate("status");
			QSet();
			break;
		}
		case Tags::dlhist:
		{
			SelectTemplate("dlhist");
			QDownloadsHistory();
			break;
		}
		case Tags::uplhist:
		{
			SelectTemplate("uplhist");
			QUploadsHistory();
			break;
		}
		case Tags::unlink:
		{
			SelectTemplate("status");
			QUnlink();
			break;
		}
		case Tags::sync:
		{
			SelectTemplate("status");
			QSyncShare();
			break;
		}
		case Tags::kill:
		{
			System::Shutdown();
			break;
		}
		case Tags::uiset:
		{
			SelectTemplate("uiset");
			QUiset();
			break;
		}
		default: throw std::runtime_error("Handler not found");
	};
}

void DefaultReactor::QUiset()
{
	for(Ui::Query::Iterator i = CurrentQuery().Begin(); i != CurrentQuery().End(); ++i)
		SetOption(i->first, i->second);
}

void DefaultReactor::QSyncShare()
{
	System::GetShareMgr()->RequestSync();
	Put("status", "Share synchronization has been requested");
}

void DefaultReactor::QUnlink()
{
	const std::string& name = CurrentQuery().Get<std::string>(Tags::name);
	if(name.find("..") != std::string::npos || name.find("/") != std::string::npos)
		throw std::runtime_error("Restricted char sequence");
	Unlink(System::GetSettings()->general.complete + "/" + name);
	Put("status", "done");
}

void DefaultReactor::QSet()
{
	for(Ui::Query::Iterator i = CurrentQuery().Begin(); i != CurrentQuery().End(); ++i)
		System::GetSettingsMgr()->SetOption(i->first, i->second);
	System::UpdateSettings();
	Put("status", "done");
}

void DefaultReactor::QDownloadCreate()
{
	const Ui::Query& q = CurrentQuery();

	if(q.Has(Tags::link)) 
		QDownloadCreateFromLink();
	else if(q.Has(Tags::sr) && q.Has(Tags::id)) 
		QDownloadCreateFromSearch();
}

void DefaultReactor::QDownloadCreateFromLink()
{
	const std::string link = Url::Decode(CurrentQuery().Get<std::string>(Ui::Tags::link));
	if(istarts_with(link, "ed2k://")) 
		QDownloadCreateFromEd2k(link);
	else if(istarts_with(link, "magnet:?")) 
		QDownloadCreateFromMagnet(link);
	else Put("status", "Link is not supported");
}

void DefaultReactor::QDownloadCreateFromMagnet(const std::string& link)
{
	std::stringstream s(link.substr(8));
	std::string line;
	DownloadRequest req;
	std::map<Ip::Endpoint, std::string> sources;
	while(std::getline(s, line, '&'))
	{
		line = Url::Decode(line);
		//std::cout << line << std::endl;
		if(istarts_with(line, "xt=urn:ed2k:")) 
			req.ed2k.FromString(line.substr(12));
		else if(istarts_with(line, "xt=urn:ed2khash:")) 
			req.ed2k.FromString(line.substr(16));
		else if(istarts_with(line, "xt=urn:bitprint:"))
		{
			Hashes::BP bp;
			bp.FromString(line.substr(16)); 
			bp.Split(req.sha1, req.ttr);
		}
		else if(istarts_with(line, "xt=urn:sha1:")) 
			req.sha1.FromString(line.substr(12));
		else if(istarts_with(line, "xt=urn:md5:")) 
			req.md5.FromString(line.substr(11));
		else if(istarts_with(line, "xl=")) 
			req.size = lexical_cast<file_offset_t>(line.substr(3));
		else if(istarts_with(line, "dn=")) req.name = line.substr(3);
		else if(istarts_with(line, "xs="))
		{
			try
			{
				std::size_t pos = line.find("http://");
				line.erase(0, pos + 7);
				pos = line.find("/");
				const std::string ep = line.substr(0, pos);
				const std::string uri = line.substr(pos);
				Ip::Endpoint endpoint;
				endpoint.FromString(ep);
				sources[endpoint] = uri;
			}
			catch(std::exception& e)
			{
				Log::bas 
					<< "Couldn't parse magnet xs tag: " 
					<< e.what() << std::endl;
			}
		}
	}

	if(req.sha1.Empty() && req.ed2k.Empty() && req.ttr.Empty() && req.md5.Empty()) 
		throw std::runtime_error("Link has no hash");

	DownloadPtr pDownload;
	try { pDownload = System::GetDownloadMgr()->Create(req); }
	catch (std::exception& err)
	{
		Put("status", "Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	
	for(std::map<Ip::Endpoint, std::string>::iterator i = sources.begin(); i != sources.end(); ++i)
	{
		SourceHost src;
		src.endpoint = i->first;
		src.uri = i->second;
		pDownload->AddSource(src);
	}

	Put("status", "Download created");
}


void DefaultReactor::QDownloadCreateFromEd2k(const std::string& link)
{
	std::stringstream s(link);
	
	std::string part;
	while(std::getline(s, part, '|') && part != "file");

	DownloadRequest req;

	if(!(std::getline(s, req.name, '|'))) 
		throw std::runtime_error("Can't parse file name");

	std::getline(s, part, '|'); 
	req.size = lexical_cast<file_offset_t>(part);

	std::getline(s, part, '|');
	req.ed2k.FromString(part);

	DownloadPtr pDownload;
	try { pDownload = System::GetDownloadMgr()->Create(req); }
	catch (std::exception& err)
	{
		Put("status", "Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	
	Put("status", "Download created");
}

void DefaultReactor::QDownloadCreateFromSearch()
{
	SearcherPtr p;
	ID id;
	try
	{
		p = System::GetSearchMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::sr));
		id = CurrentQuery().Get<ID>(Ui::Tags::id);
	}
	catch(Search::Manager::Error&)
	{
		Put("status", "Bad search");
		return;
	}

	Search::Result r;
	try { r = p->GetResult(id); }
	catch (std::runtime_error&)
	{
		Put("status", "Bad result");
		return;
	}

	DownloadRequest req;
	req.sha1 = r.hit.sha1;
	req.ttr = r.hit.ttr;
	req.md5 = r.hit.md5;
	req.ed2k = r.hit.ed2k;
	req.size = r.hit.size;
	req.name = r.hit.dn;

	DownloadPtr pDownload;
	try { pDownload = System::GetDownloadMgr()->Create(req); }
	catch (std::exception& err)
	{
		Put("status", "Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	

	std::vector<Search::Result> results;
	p->DumpResults(std::back_inserter(results));
	for(std::size_t i = 0; i < results.size(); ++i)
	{
		const Search::Hit& tmp = results[i].hit;
		if(
			(!tmp.sha1.Empty() && tmp.sha1 == req.sha1) || 
			(!tmp.ttr.Empty() && tmp.ttr == req.ttr) || 
			(!tmp.md5.Empty() && tmp.md5 == req.md5) || 
			(!tmp.ed2k.Empty() && tmp.ed2k == req.ed2k)
		  )
		{
			pDownload->AddSource(results[i].host);
		}
	}

	Put("status", "Download created");
}

void DefaultReactor::QDownloadPriority()
{
	System::GetDownloadMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id))->Priority(CurrentQuery().Get<unsigned int>(Ui::Tags::priority));
	System::GetDownloadMgr()->Update();
	Put("status", "done");
}

void DefaultReactor::QStopDownload()
{
	System::GetDownloadMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id))->Pause();
	System::GetDownloadMgr()->Update();
	Put("status", "done");
}

void DefaultReactor::QResumeDownload()
{
	System::GetDownloadMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id))->Resume();
	System::GetDownloadMgr()->Update();
	Put("status", "done");
}

void DefaultReactor::QRemoveDownload()
{
	System::GetDownloadMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id))->Cancel();
	System::GetDownloadMgr()->Update();
	Put("status", "done");
}

void DefaultReactor::QDownloadInfo()
{
	DownloadPtr pdl = System::GetDownloadMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id));
	Share::FileInfo inf = pdl->GetFileInfo().Info();
	
	Put("id", inf.partial);
	Put("name", inf.name);
	Put("path", inf.path);
	Put("size", inf.size);
	Put("hrsize", Ui::HumanReadable(inf.size));
	Put("progress", Ui::Progress(pdl->GetFileMap()->CountBytes(Integrity::FULL | Integrity::VALID), pdl->GetFileMap()->CountBytes()));
	Put("downloaders", pdl->CountSources());
	Put("rate", Ui::HumanReadable(pdl->AvrRate()));
	Put("sha1", inf.sha1.Empty() ? "n/a" : inf.sha1.ToString());
	Put("ttr", inf.ttr.Empty() ? "n/a" : inf.ttr.ToString());
	Put("md5", inf.md5.Empty() ? "n/a" : inf.md5.ToString());
	Put("ed2k", inf.ed2k.Empty() ? "n/a" : inf.ed2k.ToString());
	Put("bp", (inf.sha1.Empty() || inf.ttr.Empty()) ? "n/a" : inf.sha1.ToString() + "." + inf.ttr.ToString());
	Put("tiger_min", inf.tigerTree.Empty() ? "n/a" : boost::lexical_cast<std::string>(inf.tigerTree.MinimalRange()));
	

	std::vector<FileRangeEx> ranges;
	pdl->GetFileMap()->Dump(std::back_inserter(ranges));
	foreach(FileRangeEx r, ranges)
	{
		uint percent = 100 * double(double(r.Length()) / inf.size);
		Put("chunk_size", percent);
		switch(r.Status())
		{
			case Integrity::EMPTY: Put("chunk_status", "empty"); break;
			case Integrity::FULL: Put("chunk_status", "full"); break;
			case Integrity::VALID: Put("chunk_status", "valid"); break;
			case Integrity::INVALID: Put("chunk_status", "invalid"); break;
			case Integrity::ACTIVE: Put("chunk_status", "active"); break;
			default: Put("chunk_status", "mixed");
		}
	}

	std::map<Integrity::Type, std::pair<uint, file_offset_t> > table;
	foreach(FileRangeEx r, ranges)
	{
		table[r.Status()].first++;
		table[r.Status()].second += r.Length();
	}

	Put("parts_empty", table[Integrity::EMPTY].first);
	Put("parts_empty_p", Ui::Progress(table[Integrity::EMPTY].second, inf.size));
	Put("parts_full", table[Integrity::FULL].first);
	Put("parts_full_p", Ui::Progress(table[Integrity::FULL].second, inf.size));
	Put("parts_valid", table[Integrity::VALID].first);
	Put("parts_valid_p", Ui::Progress(table[Integrity::VALID].second, inf.size));
	Put("parts_invalid", table[Integrity::INVALID].first);
	Put("parts_invalid_p", Ui::Progress(table[Integrity::INVALID].second, inf.size));
	Put("parts_active", table[Integrity::ACTIVE].first);
	Put("parts_active_p", Ui::Progress(table[Integrity::ACTIVE].second, inf.size));

	DumpDownloaders(*CurrentTemplate(), CurrentQuery().Get<ID>(Tags::id));

	std::vector<SourceHostEx> sources;
	pdl->CopySources(std::back_inserter(sources));
	uint nsource = 0;
	foreach(const SourceHostEx& host, sources)
	{
		++nsource;
		Put("source_number", nsource);
		Put("source_endpoint", host.endpoint.ToString());
		Put("source_connections", host.connections);
		Put("source_max", host.maxConnections);
		const std::time_t after = 
			System::Now() < host.connectAfter ? 
			host.connectAfter - System::Now() : 0;
		Put("source_after", after);
		Put("source_nick", Url::Encode(host.nick));
	}
}

void DefaultReactor::QSearchResults()
{
	SearcherPtr pSearcher;
	ID id = CurrentQuery().Get<ID>(Ui::Tags::id);
	pSearcher = System::GetSearchMgr()->Get(id);

	//std::sort(results.begin(), results.end(), Ui::ResultsComparer());
	Search::Criteria criteria = pSearcher->GetCriteria();
	//Put("endless", criteria.endless);
	Put("dn", NameFromCriteria(criteria));
	Put("id", id);

	if(criteria.min) Put("min", Ui::HumanReadable(criteria.min));
	if(criteria.max) Put("max", Ui::HumanReadable(criteria.max));

	Put("extensions", Ui::FormatExtensions(criteria.extensions.begin(), 
			criteria.extensions.end()));

	typedef std::vector<Search::Result> ResultsContainer;
	ResultsContainer results;
	pSearcher->DumpResults(std::back_inserter(results));
	std::vector<Ui::SearchResultGroup> groups;
	Ui::CreateOrderedSRGroups(results.begin(), results.end(), std::back_inserter(groups));
	const SortOption sopt = GetSortOption(Ui::Tags::sres);
	std::sort(groups.begin(), groups.end(), Ui::SRGSortPredicate(sopt.SortBy()));
	if(!sopt.Forward()) std::reverse(groups.begin(), groups.end());
	//Ui::SRGSort(groups.begin(), groups.end(), GetSortOption(Ui::Tags::sres));

	WritePage(
			groups.begin(), 
			groups.end(), 
			Ui::SearchResultWriter(CurrentTemplate(), GetTemplate("resultsgroup"), id)
			);

	/*
	if(results.empty()) return;

	const uint perPage = System::GetSettings()->webui.pageLines;
	const uint pagen = command_.Has(Ui::Tags::page) ? command_.Get<uint>(Ui::Tags::page) - 1 : 0;
	const uint totalPages = CountPages(groups.size(), perPage);

	for(uint i = 1; i <= totalPages; ++i) Put("pagen", i);
	Put("page_cur", pagen + 1);
	Put("page_total", totalPages);

	PagedOutput(pagen, Controller::LinesPerPage(), groups.begin(), groups.end(), 
			SearchResultWriter(tpl_, Controller::StyleRoot() + "/resultsgroup.tpl", id));
			*/
}

void DefaultReactor::QStopSearch()
{
	System::GetSearchMgr()->Get(CurrentQuery().Get<ID>(Tags::id))->SetRate(0); 
	Put("status", "done");
}

void DefaultReactor::QResumeSearch()
{
	System::GetSearchMgr()->Get(CurrentQuery().Get<ID>(Tags::id))->SetRate(Search::Manager::BaseRate()); 
	Put("status", "done");
}

void DefaultReactor::QRemoveSearch()
{
	SearcherPtr p = System::GetSearchMgr()->Get(CurrentQuery().Get<ID>(Ui::Tags::id));
	System::GetSearchMgr()->Detach(p);
	Put("status", "done");
}

void DefaultReactor::QNewSearch()
{
	Search::Criteria criteria;

	const Ui::Query& q = CurrentQuery();

	const std::string dn = q.Get<std::string>(Ui::Tags::dn);
	if(istarts_with(dn, "urn:sha1:")) criteria.sha1.FromString(dn.substr(9));
	else if(istarts_with(dn, "urn:ttr:")) criteria.ttr.FromString(dn.substr(8));
	else if(istarts_with(dn, "urn:ed2k:")) criteria.ed2k.FromString(dn.substr(9));
	else if(istarts_with(dn, "urn:md5:")) criteria.md5.FromString(dn.substr(8));
	else criteria.dn = dn;

	if(q.Has(Ui::Tags::min))
		criteria.min = Ui::GetSizeValue(q.Get<std::string>(Ui::Tags::min));
	if(q.Has(Ui::Tags::max))
		criteria.max = Ui::GetSizeValue(q.Get<std::string>(Ui::Tags::max));
	if(q.Has(Ui::Tags::media))
	{
		if(q.Get<std::string>(Ui::Tags::media) != "any")
			criteria.media = StaticName::FromString(q.Get<std::string>(Ui::Tags::media));
	}
	if(q.Has(Ui::Tags::ext))
	{
		std::stringstream s(q.Get<std::string>(Ui::Tags::ext));
		std::string ext;
		while(s >> ext) criteria.extensions.insert(boost::to_lower_copy(ext));
	}

	try 
	{
		System::GetSearchMgr()->Create(criteria, Search::Manager::USER);
		Put("status", "New search created");
	}
	catch (std::exception& e)
	{
		Put("status", e.what());
	}
}

void DefaultReactor::QStatus()
{
	Put("full_name", App::fullname);
	Put("total_downloads", System::GetDownloadMgr()->Count());
	Put("total_uploads", System::GetUploadMgr()->Count());
	Put("total_searches", System::GetSearchMgr()->CountUserSearches());
	Put("hr_avr_bw_in", Ui::HumanReadable(System::GetTraffIn()->Usage()));
	Put("hr_avr_bw_out", Ui::HumanReadable(System::GetTraffOut()->Usage()));
	Put("firewalled", (System::IsFirewalled() ? "yes" : "no"));
	Put("uptime", Ui::TimeRange(System::Now() - System::Started()));
}

void DefaultReactor::QVersion()
{
	const UpdatesWatch* pUpdate = System::GetUpdatesWatch();
	if(pUpdate->NewVersion())
	{
		Put("version", pUpdate->Tag());
		Put("vlink", pUpdate->Link());
		std::string comments = pUpdate->Text();
		boost::replace_all(comments, "\n", "<br>");
		Put("vcomments", comments);
	}
}

void DefaultReactor::QDownloadsHistory()
{
	if(CurrentQuery().Has(Ui::Tags::purge)) System::GetHistory()->ClearDownloads();

	Put("dlhist_total_files", System::GetHistory()->GetDownloads().size());
	foreach(const History::Download& d, System::GetHistory()->GetDownloads())
	{
		Put("dlhist_name", Ui::AdaptString(FileSystem::FileName(d.path)));
		Put("dlhist_type", Ui::FileType(d.path));
		Put("dlhist_size", Ui::HumanReadable(d.size));
	}
}

void DefaultReactor::QUploadsHistory()
{
	if(CurrentQuery().Has(Ui::Tags::purge)) System::GetHistory()->ClearUploads();

	Put("uplhist_total_files", System::GetHistory()->GetUploads().size());
	file_offset_t sz = 0;
	foreach(const History::Upload& u, System::GetHistory()->GetUploads())
	{
		sz += u.transferred;

		Put("uplhist_name", Ui::AdaptString(FileSystem::FileName(u.object)));
		Put("uplhist_size", Ui::HumanReadable(u.transferred));
		Put("uplhist_address", u.endpoint.address.ToString());
		Put("uplhist_nick", Url::Decode(u.nick));
		Put("uplhist_type", Ui::FileType(u.object));
		Put("uplhist_client", Ui::AdaptString(u.client));
	}

	Put("uplhist_total_size", Ui::HumanReadable(sz));
}

void DefaultReactor::QDownloads()
{
	Ui::Template tplDlrs = GetTemplate("downloaders");

	std::vector<DownloadPtr> dls;
	System::GetDownloadMgr()->Dump(std::back_inserter(dls));
	Ui::Comparers::Download comparer(GetSortOption(Ui::Tags::adl));
	std::sort(dls.begin(), dls.end(), comparer);

	Put("total_downloads", dls.size());
	for(uint i = 0; i < dls.size(); ++i)
	{
		DownloadPtr p = dls[i];
		Share::FileInfo inf = p->GetFileInfo().Info();

		Put("download_name", Ui::AdaptString(inf.name));
		Put("download_size", Ui::HumanReadable(inf.size));
		Put("download_rate", Ui::HumanReadable(p->AvrRate()));
		Put("sources", p->CountSources());
		Put("active_sources", p->CountDownloaders());
		Put("progress", Ui::Progress(p->GetFileMap()->CountBytes(Integrity::FULL | Integrity::VALID), p->GetFileMap()->CountBytes()));
		Put("download_id", inf.partial);
		Put("priority", int(p->Priority()));
		Put("dl_paused", p->Status() == Download::PAUSE);

		switch(p->Status())
		{
			case Download::TRANSFER: Put("dl_status", "transfer"); break; 
			case Download::HASH: Put("dl_status", "hash"); break; 
			case Download::MOVE: Put("dl_status", "move"); break; 
			case Download::PAUSE: Put("dl_status", "paused"); break; 
			case Download::STOP: Put("dl_status", "queued"); break; 
			case Download::ERROR: Put("dl_status", "error"); break; 
			default: assert(!"can't be here");
		}

		
//		if( !Details::ExpandDownloads() ) 
//		{
//			Put("downloaders", "");
//			continue;
//		}
	

		tplDlrs.ClearValues();
		DumpDownloaders(tplDlrs, inf.partial);

		Put("downloaders", tplDlrs);
	}
}

void DefaultReactor::DumpDownloaders(Ui::Template& tpl, ID id)
{
	DownloadPtr pdl = System::GetDownloadMgr()->Get(id);
	typedef boost::shared_ptr <Downloader> DownloaderPtr;
	std::vector< DownloaderPtr > downloaders;
	pdl->Dump(std::back_inserter(downloaders));

	foreach(DownloaderPtr pDlr, downloaders)
	{
		tpl.Put("dlr_address", pDlr->HostInfo()->endpoint.ToString());
		tpl.Put("dlr_pushed", pDlr->Pushed());
		
		switch (pDlr->Status()) 
		{
			case Downloader::IDLE: tpl.Put("dlr_status", "idle"); break;
			case Downloader::ERROR: tpl.Put("dlr_status", "error"); break;
			case Downloader::CONNECT: tpl.Put("dlr_status", "connect"); break;
			case Downloader::TRANSFER: tpl.Put("dlr_status", pDlr->Task() == Downloader::FETCH_FILE ? "file" : "tiger"); break;
			case Downloader::CHAT: tpl.Put("dlr_status", "talking"); break;
			case Downloader::QUEUE: tpl.Put("dlr_status", "queued"); break;
			case Downloader::CLOSED: tpl.Put("dlr_status", "closed"); break;
		};
			
		tpl.Put("dlr_left", Ui::RankedNumber(pDlr->GetRange().First(), SpaceString()));
		tpl.Put("dlr_right", Ui::RankedNumber(pDlr->GetRange().Last(), SpaceString()));
		tpl.Put("dlr_length", Ui::RankedNumber(pDlr->GetRange().Length(), SpaceString()));
		tpl.Put("dlr_total", Ui::HumanReadable(pDlr->Transferred()));
		tpl.Put("dlr_qnum", pDlr->QueuePos());
		tpl.Put("dlr_qsize", pDlr->QueueTotal());;
		tpl.Put("dlr_rate", Ui::HumanReadable(pDlr->AvrRate()));
	}
}

void DefaultReactor::QUploads()
{
	if(CurrentQuery().Has(Ui::Tags::purge)) System::GetHistory()->ClearUploads();

	std::vector<Uploader::Ptr> ptrs;
	System::GetUploadMgr()->Dump(std::back_inserter(ptrs));
	Put("total_uploads", ptrs.size());
	for(unsigned i = 0; i < ptrs.size(); ++i)
	{
		Uploader::Ptr p = ptrs[i];
		Share::ManagedInfo inf = p->GetFileInfo();
		if(!inf.Lock()) continue;

		if(p->Status() != Uploader::QUEUED)
		{
			Put("a_name", Ui::AdaptString(inf.Name()));
			Put("a_size", Ui::HumanReadable(p->Sent()));
			Put("a_rate", p->AvrRate() / 1024);
			Put("a_address", p->Address().address.ToString());
			Put("a_nick", Url::Decode(p->Nick()));
			Put("a_type", Ui::FileType(inf.Name()));
			Put("a_client", Ui::AdaptString(p->Client()));
		}
		else
		{
			Put("q_name", Ui::AdaptString(inf.Name()));
			Put("q_address", p->Address().address.ToString());
			Put("q_nick", Url::Decode(p->Nick()));
			Put("q_type", Ui::FileType(inf.Name()));
			Put("q_client", Ui::AdaptString(p->Client()));
		}
	}
}

void DefaultReactor::QIncoming()
{
	std::vector<std::string> paths;

	FileSystem::ScanDirectory(System::GetSettings()->general.complete, std::back_inserter(paths), FileSystem::REGULAR_FILE, FileSystem::NOT_FOLLOW);

	unsigned n = 0;
	foreach(const std::string& s, paths)
	{
		++n;
		Put("name", Ui::AdaptString(FileSystem::FileName(s)));
		Put("size", Ui::HumanReadable(FileSystem::FileSize(s)));
		Put("type", Ui::FileType(s));
	}

	Put("total_files", n);
}

void DefaultReactor::QSettings()
{
	using namespace Settings::Options;
	const Settings::Storage* p = System::GetSettings();
	Put(std::string(userName), p->general.userName);
	Put(webuiPort, p->webui.port);
	Put(telnetPort, p->telnet.port);
	Put(webuiPageSize, p->webui.pageSize);
	Put(telnetPageSize, p->telnet.pageSize);
	
	std::string s;
	foreach(IpSegment seg, p->general.uisegments)
	{
		s += seg.First().ToString();
		if(seg.First() != seg.Last())
			s += "-" + seg.Last().ToString();
		s += "; ";
	}
	Put(remoteRanges, s);

	Put(webuiStyle, p->webui.style);
	Put(telnetStyle, p->telnet.style);
	Put(listenPort, p->net.listenPort);
	switch(p->net.firewalled)
	{
		case Settings::YES: s = "yes"; break;
		case Settings::NO: s = "no"; break;
		default: s = "auto"; break;
	}
	Put(firewalled, s);
	Put("max_bw_in_kb", p->net.maxBwIn / 1024);
	Put("max_bw_out_kb", p->net.maxBwOut / 1024);
	
	s.clear();
	foreach(const std::string& path, p->share.folders)
		s += path + "; ";
	Put(share, s);
	
	Put(complete, p->general.complete);
	Put(incomplete, p->general.incomplete);
	Put(maxHubs, p->net.maxHubs);
	Put(uploadsPerHost, p->net.uploadsPerHost);
	Put(maxUploads, p->net.maxUploads);
	Put(queueSize, p->net.queueSize);
	Put(maxDownloads, p->net.maxDownloads);
	Put(maxFiles, p->net.maxFiles);
	Put(hashRate, p->share.hashRate);
}

void DefaultReactor::QLog()
{
	const unsigned int MAX = CurrentQuery().Has(Tags::ps) ? CurrentQuery().Get<unsigned int>(Tags::ps) : PageSize();
	const std::string log = App::Home() + "/sharelin.log";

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
		Put("level", level);
		Put("line", timestamp + " " + message);
	}
}


void DefaultReactor::QShare()
{
	typedef std::vector<Share::ManagedInfo> ShareVec;
	ShareVec v;
	System::GetShareMgr()->Dump(std::back_inserter(v));

	WritePage(
			v.begin(), 
			v.end(), 
			Ui::ShareWriter(CurrentTemplate()), 
			Ui::Comparers::SharedFiles(GetSortOption(Ui::Tags::sfl))
			);

	/*
	WritePageInfo(page, pageSize, v.size());
	Ui::Comparers::SharedFiles comparer(GetSortOption(Ui::Tags::sfl));
	WritePage(v.begin(), v.end(), page, pageSize, Ui::ShareWriter(*CurrentTemplate()));
	*/
}

void DefaultReactor::QSearches()
{
	typedef boost::shared_ptr<Search::Searcher> SearcherPtr;
	typedef std::list<SearcherPtr> SearchersType;
	SearchersType searchers;
	System::GetSearchMgr()->DumpSearchers(std::back_inserter(searchers));
	Put("total_searches", System::GetSearchMgr()->CountUserSearches());

	for(SearchersType::iterator i = searchers.begin(); i != searchers.end(); ++i)
	{
		SearcherPtr p = *i;
		if(p->GetID() == INVALID_ID) continue;

		Search::Criteria crit = p->GetCriteria();
		Put("id", p->GetID());
		std::stringstream s;
		s << Ui::NameFromCriteria(crit);
		if(crit.min) s << ", Min: " << Ui::HumanReadable(crit.min);
		if(crit.max) s << ", Max: " << Ui::HumanReadable(crit.max);
		Put("criteria", s.str());

		std::string exts;
		foreach(const std::string& s, crit.extensions) exts += s + " ";
		Put("extensions", exts);

		Put("hits", p->CountResults());
		Put("active", p->Rate());
	}
}


void DefaultReactor::QNeighbors()
{
	int counter = 0;

	typedef boost::shared_ptr<G2Node> NodePtr;
	typedef std::vector < NodePtr > Hubs;
	Hubs hubs;
	System::GetNetwork()->CopyHubs(std::back_inserter(hubs));
	foreach(NodePtr p, hubs)
	{
		Put("h_num", ++counter);
		Put("h_address", p->Info().endpoint.ToString());
		Put("h_good_packets", p->Stats().goodPackets);
		Put("h_bad_packets", p->Stats().badPackets);
		Put("h_sent_packets", p->Stats().sentPackets);
		Put("h_connected_time", Ui::TimeRange(System::Now() - p->Stats().startTime));
	}

	typedef boost::shared_ptr<G2Handshake> HandshakePtr;
	typedef std::vector < HandshakePtr > Handshakes;
	Handshakes handshakes;
	System::GetNetwork()->CopyHandshakes(std::back_inserter(handshakes));
	counter = 0;
	foreach(HandshakePtr p, handshakes)
	{
		Put("hs_num", ++counter);
		Put("hs_address", p->GetEndpoint().ToString());
		if(p->Connecting()) Put("hs_connection_status", "connecting");
		else Put("hs_connection_status", "handshaking");
	}
}


