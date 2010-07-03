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

#include "webuicontrol.hpp"
#include "ui/command.hpp"
#include "ui/template.hpp"
#include "uicommons.hpp"
#include <identity.hpp>
#include "g2node.hpp"
#include <boost/shared_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>
#include <iostream>
#include "media.hpp"
#include "searchmanager.hpp"
#include "searcher.hpp"
#include "settings.hpp"
#include "system.hpp"
#include "g2net.hpp"
#include "downloadmanager.hpp"
#include "download.hpp"
#include "ui/sortprefs.hpp"
#include "filemap.hpp"
#include "foreach.hpp"
#include "downloader.hpp"
#include "url.hpp"
#include "sharedefs.hpp"
#include "searchdefs.hpp"
#include "downloadrequest.hpp"
#include "uploader.hpp"
#include "uploadmanager.hpp"

using boost::lexical_cast;
using boost::starts_with;

typedef boost::shared_ptr<Search::Searcher> SearcherPtr;

WebuiControl::WebuiControl(const ui::Command& command, std::string& result):
	command_(command)
{
	try 
	{ 
		if(command_.HasValue(ui::tags::sort) && command_.HasValue(ui::tags::sortby))
		{
			const uint64 id = command_.Get<uint64>(ui::tags::sort);
			const uint64 sortby = command_.Get<uint64>(ui::tags::sortby);
			System::GetSettings()->webui.sortPrefs.Update(id, sortby);

		}

		Do(); 
	}
	catch(std::exception& e)
	{
		result = "Error occured: " + std::string(e.what());
		return;
	}

	page_.Put("content", content_);
	page_.Format(result);
}

std::string WebuiControl::Tpl(const std::string& fname) 
{
	return System::GetSettings()->general.appHome + "/webui/default/" + fname + ".tpl";
}

void WebuiControl::Page(const std::string& fname, std::string name)
{
	page_.Load(Tpl(fname));
	page_.Put("pgname", name);
}

void WebuiControl::Content(const std::string& fname)
{
	content_.Load(Tpl(fname));
}

void WebuiControl::CntCreateSearch()
{
	Search::Criteria criteria;

	criteria.dn = command_.Get(ui::tags::dn);
	if(command_.HasValue(ui::tags::min))
		criteria.min = ui::GetSizeValue(command_.Get(ui::tags::min));
	if(command_.HasValue(ui::tags::max))
		criteria.max = ui::GetSizeValue(command_.Get(ui::tags::max));
	if(command_.HasValue(ui::tags::media))
		criteria.mediaType = Media::FromString(command_.Get(ui::tags::media));
	if(command_.HasValue(ui::tags::ext))
	{
		std::stringstream s(command_.Get(ui::tags::ext));
		std::string ext;
		while(s >> ext)
			criteria.extensions.insert(ext);
	}
	System::GetSearch()->Create(criteria, Search::Manager::USER);
}

void WebuiControl::CntSearchResults()
{
	SearcherPtr pSearcher;
	Content("results");
	ID id = command_.Get<ID>(ui::tags::show);
	pSearcher = System::GetSearch()->Get(id);

	typedef std::vector<Search::Result> ResultsContainer;
	ResultsContainer results;
	pSearcher->DumpResults(std::back_inserter(results));

	Search::Criteria criteria = pSearcher->GetCriteria();
	//Put("endless", criteria.endless);
	Put("dn", criteria.dn);
	Put("id", id);

	if(criteria.min)
		Put("min", ui::HumanReadable(criteria.min));
	if(criteria.max)
		Put("max", ui::HumanReadable(criteria.max));
	Put("extensions", ui::FormatExtensions(criteria.extensions.begin(), 
				criteria.extensions.end()));

	ui::SRGroupContainer groups;
	ui::CreateOrderedSRGroups(results.begin(), results.end(), groups, System::GetSettings()->webui.sortPrefs.Option(ui::tags::sres));

	ui::Template tpl_group(Tpl("resultsgroup"));

 	for(ui::SRGroupContainer::iterator i = groups.begin(); i != groups.end(); ++i)
 	{
 		tpl_group.ClearValues();
		size_t showNames = 2;
		std::string fileType;
 		for(ui::SearchResultGroup::RankedNames::iterator iName = i->names.begin(); iName != i->names.end() && showNames; ++iName, --showNames)
 		{
 			tpl_group.Put("name", ui::AdaptString(iName->first));
 			tpl_group.Put("rid", iName->second);
 			tpl_group.Put("sid", id);
 			if(fileType.empty())
				fileType = ui::FileType(iName->first);
 
 		}
 
 		Put("name", tpl_group);
 		Put("size", ui::HumanReadable(i->fileSize));
 		Put("type", fileType);
		Put("sources", i->sources);
 	}
}

void WebuiControl::Do()
{
	switch(command_.Cmd())
	{
		case ui::tags::kill:
		{
			System::Shutdown();
			return;
		}

		case ui::tags::home: 
		{
			Page("page", "home");
			CntHome();

			break;
		}
		case ui::tags::srch: 
		{	
			Page("page", "search");
			if(command_.HasValue(ui::tags::dn)) 
				CntCreateSearch();
			else if(command_.HasValue(ui::tags::show))
				CntSearchResults();
			else if(command_.HasValue(ui::tags::stop))
				System::GetSearch()->Get(command_.Get<ID>(ui::tags::stop))->SetRate(0); 
			CntShowSearches();

			break;
		}
		case ui::tags::settings:
		{
			Page("page");
			CntShowSettings();
			break;
		}
		case ui::tags::upl:
		{
			Page("page");
			CntShowAllUploads();
			break;
		}
		case ui::tags::dl:
		{
			if(command_.HasValue(ui::tags::expand))
			{
				System::GetSettings()->webui.expandDownloads = command_.Get(ui::tags::expand) == "yes";
			}

			if(command_.HasValue(ui::tags::link))
			{
				Page("status");
				CntCreateDownloadFromLink();
			}

			if(command_.HasValue(ui::tags::srch) && command_.HasValue(ui::tags::id))
			{
				Page("status");
				CntCreateDownload();
			}
			else if(command_.HasValue(ui::tags::info))
			{
				Page("page");
				CntShowDownload();
			}
			else 
			{
				if(command_.HasValue(ui::tags::del))
					System::GetDownloads()->Get(command_.Get<ID>(ui::tags::del))->Cancel();
				if(command_.HasValue(ui::tags::stop))
					System::GetDownloads()->Get(command_.Get<ID>(ui::tags::stop))->Pause();
				if(command_.HasValue(ui::tags::resume))
					System::GetDownloads()->Get(command_.Get<ID>(ui::tags::resume))->Resume();
				System::GetDownloads()->Update();

				Page("page", "downloads");
				CntShowAllDownloads();
			}
			break;
		}
	}
}

void WebuiControl::CntCreateDownloadFromLink()
{
	const std::string link = url::Decode(command_.Get(ui::tags::link));
	if(starts_with(link, "ed2k://")) CntCreateDownloadFromEd2k(link);
	else if(starts_with(link, "magnet:?")) CntCreateDownloadFromMagnet(link);
	else content_.PutLine("link is not supported");
}

void WebuiControl::CntCreateDownloadFromMagnet(const std::string& link)
{
	std::stringstream s(link.substr(8));
	std::string line;
	DownloadRequest req;
	while(std::getline(s, line, '&'))
	{
		line = url::Decode(line);
		std::cout << line << std::endl;
		if(starts_with(line, "xt=urn:ed2k:")) req.ed2k.FromString(line.substr(12));
		else if(starts_with(line, "xt=urn:ed2khash:")) req.ed2k.FromString(line.substr(16));
		else if(starts_with(line, "xt=urn:bitprint:"))
		{
			Hashes::BP bp;
			bp.FromString(line.substr(16)); 
			bp.Split(req.sha1, req.ttr);
		}
		else if(starts_with(line, "xt=urn:sha1:")) req.sha1.FromString(line.substr(12));
		else if(starts_with(line, "xt=urn:md5:")) req.md5.FromString(line.substr(11));
		else if(starts_with(line, "xl=")) req.size = lexical_cast<file_offset_t>(line.substr(3));
		else if(starts_with(line, "dn=")) req.name = line.substr(3);
	}

	if(req.sha1.Empty() && req.ed2k.Empty() && req.ttr.Empty() && req.md5.Empty()) throw std::runtime_error("Link has no hash");

	DownloadPtr pDownload;
	try { pDownload = System::GetDownloads()->Create(req); }
	catch (std::exception& err)
	{
		Put("text", "Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	
	Put("text", "Download created");
}


void WebuiControl::CntCreateDownloadFromEd2k(const std::string& link)
{
	std::stringstream s(link);
	
	std::string part;
	while(std::getline(s, part, '|') && part != "file");

	DownloadRequest req;

	if(!(std::getline(s, req.name, '|'))) throw std::runtime_error("Can't parse file name");

	std::getline(s, part, '|'); 
	req.size = lexical_cast<file_offset_t>(part);

	std::getline(s, part, '|');
	req.ed2k.FromString(part);

	DownloadPtr pDownload;
	try { pDownload = System::GetDownloads()->Create(req); }
	catch (std::exception& err)
	{
		Put("text", "Can't create download. Reason: " + std::string(err.what()));
		return; 
	}
	
	Put("text", "Download created");
}

void WebuiControl::CntShowSettings()
{
	Content("settings");
	Settings* p = System::GetSettings();
	Put("username", p->general.userName);
	Put("webuiport", p->webui.port);
	
	std::string s;
	/*
	IpRanges::iterator ir;
	for(ir = settings.net.remote_ui_ranges.begin(); 
			  ir != settings.net.remote_ui_ranges.end(); ir++) {
		if(ir != settings.net.remote_ui_ranges.begin()) s += ", ";
		s += IpToStr(ir->first);
		if(ir->second) s += "-" + IpToStr(ir->second);
	}
	*/
	Put("remoteranges", s);
	
	Put("telnetport", p->telnet.port);
	Put("statistics", "");
	Put("webuistyle", p->webui.style);
	Put("listenport", p->net.listenPort);
	Put("directable", p->net.directAble);
	Put("max_bw_in_kb", p->net.maxBwIn / 1024);
	Put("max_bw_out_kb", p->net.maxBwOut / 1024);
	
	/*
	s.clear();
	for(std::vector<std::string>::iterator i = settings.lib.folders.begin(); 
			  i != settings.lib.folders.end(); i++) 
		s += *i + "; ";
		*/
	Put("share", s);
	
	Put("complete", p->general.complete);
	Put("incomplete", p->general.incomplete);
	Put("maxhubs", p->net.maxHubs);
	Put("uploadsperhost", p->net.uploadsPerHost);
	Put("maxuploads", p->net.maxUploads);
	Put("queuesize", p->net.queueSize);
	Put("maxdownloads", p->net.maxDownloads);
	Put("maxfiles", p->net.maxFiles);
	Put("hashrate", p->share.hashRate);
}

void WebuiControl::CntShowAllUploads()
{
	Content("uploads");
	std::vector<Uploader::Ptr> ptrs;
	System::GetUploads()->Dump(std::back_inserter(ptrs));
	Put("total_uploads", ptrs.size());
	for(unsigned i = 0; i < ptrs.size(); ++i)
	{
		Uploader::Ptr p = ptrs[i];
		share::ManagedInfo inf = p->GetFileInfo();
		if(p->Status() != Uploader::QUEUED)
		{
			Put("a_name", ui::AdaptString(inf.Name()));
			Put("a_size", ui::HumanReadable(p->Sent()));
			Put("a_rate", p->AvrRate() / 1024);
			Put("a_address", p->Address().address.ToString());
			Put("a_nick", url::Decode(p->Nick()));
			Put("a_type", ui::FileType(inf.Name()));
		}
		else
		{
			Put("q_name", ui::AdaptString(inf.Name()));
			Put("q_address", p->Address().address.ToString());
			Put("q_nick", url::Decode(p->Nick()));
			Put("q_type", ui::FileType(inf.Name()));
		}
	}

	Put("total_history", 0);
	Put("total_size", 0);
}

void WebuiControl::CntShowDownload()
{
	Content("dlinfo");
	DownloadPtr pdl = System::GetDownloads()->Get(command_.Get<ID>(ui::tags::info));
	share::FileInfo inf = pdl->GetFileInfo().Info();
	
	Put("id", inf.partial);
	Put("name", inf.name);
	Put("path", inf.path);
	Put("size", inf.size);
	Put("hrsize", ui::HumanReadable(inf.size));
	Put("progress", "n/a");
	Put("downloaders", "n/a");
	Put("rate", ui::HumanReadable(pdl->AvrRate()));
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
	Put("parts_empty_p", ui::Progress(table[Integrity::EMPTY].second, inf.size));
	Put("parts_full", table[Integrity::FULL].first);
	Put("parts_full_p", ui::Progress(table[Integrity::FULL].second, inf.size));
	Put("parts_valid", table[Integrity::VALID].first);
	Put("parts_valid_p", ui::Progress(table[Integrity::VALID].second, inf.size));
	Put("parts_invalid", table[Integrity::INVALID].first);
	Put("parts_invalid_p", ui::Progress(table[Integrity::INVALID].second, inf.size));
	Put("parts_active", table[Integrity::ACTIVE].first);
	Put("parts_active_p", ui::Progress(table[Integrity::ACTIVE].second, inf.size));
}

void WebuiControl::CntShowAllDownloads()
{
	Content("downloads");
	ui::Template tplDlrs(Tpl("downloaders"));

	std::vector<DownloadPtr> dls;
	System::GetDownloads()->Dump(std::back_inserter(dls));

	Put("expanded_download", System::GetSettings()->webui.expandDownloads ? "yes" : "no");

	Put("total_downloads", dls.size());
	for(uint i = 0; i < dls.size(); ++i)
	{
		DownloadPtr p = dls[i];
		share::FileInfo inf = p->GetFileInfo().Info();
		Put("expanded_download", System::GetSettings()->webui.expandDownloads ? "yes" : "no");

		Put("download_name", ui::AdaptString(inf.name));
		Put("download_size", ui::HumanReadable(inf.size));
		Put("download_rate", lexical_cast<std::string>(p->AvrRate() / 1024));
		Put("sources", p->CountSources());
		Put("active_sources", p->CountDownloaders());
		Put("progress", ui::Progress(p->GetFileMap()->CountBytes(Integrity::FULL | Integrity::VALID), p->GetFileMap()->CountBytes()));
		Put("download_id", inf.partial);
		Put("priority", int(p->Priority()));
		Put("dl_paused", p->Status() == Download::PAUSE);

		switch(p->Status())
		{
			case Download::TRANSFER: Put("status", "transfer"); break; 
			case Download::HASH: Put("status", "hash"); break; 
			case Download::MOVE: Put("status", "move"); break; 
			case Download::PAUSE: Put("status", "paused"); break; 
			case Download::STOP: Put("status", "queued"); break; 
			case Download::ERROR: Put("status", "error"); break; 
			default: assert(!"can't be here");
		}

		if( !System::GetSettings()->webui.expandDownloads ) 
		{
			Put("downloaders", "");
			continue;
		}

		tplDlrs.ClearValues();
		typedef boost::shared_ptr <Downloader> DownloaderPtr;
		std::vector< DownloaderPtr > downloaders;
		p->Dump(std::back_inserter(downloaders));

		foreach(DownloaderPtr pDlr, downloaders)
		{
			ui::Template& t = tplDlrs;
			t.Put("address", pDlr->HostInfo()->endpoint.ToString());
			t.Put("pushed", pDlr->Pushed());
			
			switch (pDlr->Status()) 
			{
				case Downloader::IDLE: t.Put("status", "idle"); break;
				case Downloader::ERROR: t.Put("status", "error"); break;
				case Downloader::CONNECT: t.Put("status", "connect"); break;
				case Downloader::TRANSFER: t.Put("status", pDlr->Task() == Downloader::FETCH_FILE ? "file" : "tiger"); break;
				case Downloader::CHAT: t.Put("status", "talking"); break;
				case Downloader::QUEUE: t.Put("status", "queued"); break;
				case Downloader::CLOSED: t.Put("status", "closed"); break;
			};
				
			t.Put("left", ui::RankedNumber(pDlr->GetRange().First(), "&nbsp;"));
			t.Put("right", ui::RankedNumber(pDlr->GetRange().Last(), "&nbsp;"));
			t.Put("length", ui::RankedNumber(pDlr->GetRange().Length(), "&nbsp;"));
			t.Put("total", ui::HumanReadable(pDlr->Received()));
			t.Put("qnum", pDlr->QueuePos());
			t.Put("qsize", pDlr->QueueTotal());;
			t.Put("rate", ui::HumanReadable(pDlr->AvrRate()));
		}

		Put("downloaders", tplDlrs);
	}

	//Settings::SortOption sopt = app_.pSettings->webui.sortOptions[ui::tags::dl];
	//ui::CreateOrderedSRGroups(results.begin(), results.end(), groups, sopt.sortby, sopt.forward);
	/*
	
	for(uint i = 0; i < ids.size(); i++) 
	{
		DownloadInfo inf;
		if(!download_manager.GetDownloadInfo(ids[i], inf))
			continue;
		
		Put("download_name", AdaptString(inf.file_name));
		Put("download_size", ui::HumanReadable(pinf->size));
		Put("download_rate", ToString(inf.avr_in/1024) + "kbps");
		Put("sources", inf.total_sources);
		Put("active_sources", inf.downloaders.size());
		Put("progress", inf.status == Download::MOVE ? "Moving" : ToString(ui::Progress(inf.file_map->BytesInParts(Integrity::FULL | Integrity::VALID), pinf->size)));
		Put("download_id", ids[i]);
		Put("priority", int(inf.priority));
		Put("dl_paused", inf.status == Download::PAUSED);
		Put("expanded_download", prefGeneral.Get(wui::showDownloaders));
		switch(inf.status)
		{
			case Download::TRANSFER: Put("status", "transfer"); break;
			case Download::HASH: Put("status", "hash"); break;
			case Download::MOVE: Put("status", "move"); break;
			case Download::DONE: Put("status", "done"); break;
			case Download::PAUSED: Put("status", "paused"); break;
			case Download::QUEUED: Put("status", "queued"); break;
			case Download::STOPPED: Put("status", "stopped"); break;
			case Download::ERROR: Put("status", "error"); break;
			case Download::CANCELED: Put("status", "canceled"); break;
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
			Put("downloaders", tpl_dlr);
		}
		else Put("downloaders", "");

	}
	
	Statistics::DownloadedFilesType recently = statisticsManager.GetStatistics().recentlyDownloaded;
	for(Statistics::DownloadedFilesType::iterator i = recently.begin(); i != recently.end(); i++) 
	{
		Put("recently_name", i->first);
		Put("recently_type", FileType(i->first));
		
		int fd = open((settings.general.complete_folder + "/" + i->first).c_str(), O_RDONLY);
		if(fd >= 0) {
			Put("recently_size", ui::HumanReadable(lseek(fd, 0, SEEK_END)));
			close(fd);
		} else Put("recently_size", "");
	}

	return tpl.Get();
	*/
}

void WebuiControl::CntCreateDownload()
{
	Content("text");
	
	SearcherPtr p;
	ID id;
	try
	{
		p = System::GetSearch()->Get(command_.Get<ID>(ui::tags::srch));
		id = command_.Get<ID>(ui::tags::id);
	}
	catch(Search::Manager::Error&)
	{
		Put("text", "Bad search");
		return;
	}

	Search::Result r;
	try { r = p->GetResult(id); }
	catch (std::runtime_error&)
	{
		Put("text", "Bad result");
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
	try { pDownload = System::GetDownloads()->Create(req); }
	catch (std::exception& err)
	{
		Put("text", "Can't create download. Reason: " + std::string(err.what()));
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

	Put("text", "Download created");
}

void WebuiControl::CntHome()
{
	Content("home");

	Put("full_name", Ident::fullname);
	Put("total_downloads", "Not implemented");
	Put("total_uploads", "Not implemented");
	Put("total_searches", "Not implemented");
	Put("hr_avr_bw_in", "Not implemented");
	Put("hr_avr_bw_out", "Not implemented");

	typedef boost::shared_ptr<G2Node> G2NodePtr;
	typedef std::vector < G2NodePtr > NodesType;
	NodesType nodes;
	System::GetNetwork()->DumpNodes(std::back_inserter(nodes));
	for(std::size_t i = 0; i < nodes.size(); ++i)
	{
		Put("num", i + 1);
		Put("address", nodes[i]->Info().endpoint.ToString());
		switch(nodes[i]->Status())
		{
			case G2Node::CONNECT: Put("status", "connecting"); break;
			case G2Node::G2: Put("status", "connected"); break;
			case G2Node::HANDSHAKE: Put("status", "handshaking"); break;
			case G2Node::CLOSED: Put("status", "disconnecting"); break;
			default: Put("status", "unknown"); break;
		}
	}
}

void WebuiControl::CntShowSearches()
{
	Content("searches");

	typedef std::list<SearcherPtr> SearchersType;
	SearchersType searchers;
	System::GetSearch()->DumpSearchers(std::back_inserter(searchers));
	Put("total_searches", searchers.size());

	for(SearchersType::iterator i = searchers.begin(); i != searchers.end(); ++i)
	{
		SearcherPtr p = *i;
		if(p->GetID() == INVALID_ID) continue;

		Search::Criteria crit = p->GetCriteria();
		Put("id", p->GetID());
		std::stringstream s;
		s << crit.dn;
		if(crit.min) 
			s << ", Min: " << ui::HumanReadable(crit.min);
		if(crit.max) 
			s << ", Max: " << ui::HumanReadable(crit.max);
		Put("criteria", s.str());
		Put("extensions", "not implemented");
		Put("hits", p->CountResults());
		Put("active", "1");
		Put("endless", "1");
	}
}
