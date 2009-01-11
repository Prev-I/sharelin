/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008  Andrey Stroganov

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

#include "verbose.h"
#include "settings.h"
#include "tigertree.h"
#include "ttr.h"
#include "filemap.h"
#include "partialfile.h"
#include <list>
#include "misc.h"
#include <iostream>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include "download.h"
#include "hash.h"
extern Settings settings;
extern Verbose verbose;

class PFThread: public Thread {
	struct reqValidation {
		reqValidation(PartialFile* p, int64 off, int64 len) {
			p_partial = p;
			offset = off;
			length = len;
		}
		PartialFile* p_partial;
		int64 offset;
		int64 length;
	};
	
	struct reqMove {
		reqMove(const std::string& from_, const std::string& to_, Download* p_download_) {
			to = to_;
			from = from_;
			p_download = p_download_;
		}
		std::string to;
		std::string from;
		Download* p_download;
	};
	
	Mutex mx;
	std::list <reqValidation> lst_vreq;
	std::list <reqMove> lst_movereq;
	void Run();
	bool started;

public:
	void RequestValidation(PartialFile* p_partial, int64 offset, int64 length);
	void RequestMove(const std::string& from, const std::string& to, Download* p_handler);
	PFThread();
	void Cancel(PartialFile* p);
};

static PFThread pf_thread;

PFThread::PFThread()
{
	started = false;
}

void PFThread::Cancel(PartialFile* p)
{
	MLock lock(mx);
	for(std::list<reqValidation>::iterator i = lst_vreq.begin(); i != lst_vreq.end();) {
		if(i->p_partial == p)
			i = lst_vreq.erase(i);
		else
			i++;
	}
	
}

void PFThread::RequestValidation(PartialFile* p_partial, int64 offset, int64 length)
{
	MLock lock(mx);
	if(!started) {
		started = true;
		Start();
	}
	p_partial->requests++;
	lst_vreq.push_back(reqValidation(p_partial, offset, length));
}

void PFThread::Run()
{
	while(true) {
		usleep(10);
		
		mx.Lock();
		if(!lst_vreq.empty()) {
			reqValidation req = lst_vreq.front();
			lst_vreq.pop_front();
			mx.Unlock();
			PartialFile* p_partial = req.p_partial;
			
			MLock lock(p_partial->mx);
			
			TT_CONTEXT ctx;
			tt_init(&ctx);
			byte buf[1024];
			for(int64 i = req.offset; i < req.offset + req.length; i += 1024) {
				int len = MIN(1024, req.offset + req.length - i);
				int n = p_partial->Read(buf, i, len);
				assert(n > 0);
				tt_update(&ctx, buf, n);
			}
			uint64 ttr[3];
			tt_digest(&ctx, (byte*)ttr);
			
			assert(p_partial->p_tiger);
			
			TigerTree* p_tt = p_partial->p_tiger;
			
			std::string s = "PFThread: " + p_partial->file_name + " range: " + 
					itos64(req.offset) + "-" + itos(req.offset + req.length - 1);
			
			if(p_tt->IsValidRange(req.offset, req.length, ttr)) {
				p_partial->SetValid(req.offset, req.length);
				
				//this is if we didn't have a map: restore it
				p_partial->SetPresent(req.offset, req.length);
				
				p_partial->SaveMap();
				s += " valid.";
			}
			else {
				s += " invalid.";
				verbose.Print("Downloaded range " + itos64(req.offset) + "-" +
						itos64(req.offset + req.length - 1) + 
						" is invalid. Will be redownloaded.");
				p_partial->SetPresent(req.offset, req.length, false);
			}
			s += " Requests left: " + itos(p_partial->requests-1);
			verbose.PrintDev(s);
			p_partial->requests--;
			p_partial->OnRequestCompleted();
		}
		else if(!lst_movereq.empty()) {
			reqMove req = lst_movereq.front();
			lst_movereq.pop_front();
			mx.Unlock();
/*
//ONLY WHILE TESTING. BEGIN *************************************************
//Normally this phase is not needed. Tiger tree must guarantee that at 
//this point file is 100% good.
std::string verif;
HashSHA1 result_sha1;
std::string str_sha1 = req.from.substr(req.from.find_last_of("_") + 1);
HashSHA1 sha1;
sha1.SetFromBase32(str_sha1);
HashFile((req.from).c_str(), 0, &result_sha1, 0, 0, 0, 0);
if(result_sha1 != sha1) {
	std::string msg;
	msg += "VERIFICATION FAILED.\n";
	msg += "OLD NAME: " + req.from + "\n";
	msg += "NEW NAME: " + req.to + "\n";
	msg += "You shouldn't see this message. REPORT THIS BUG.\n";
	verbose.Fixme(msg);
}
//ONLY WHILE TESTING. END ***************************************************
*/
			verbose.PrintDev("PFThread: moving " + req.from + " to " + req.to);
			rename(req.from.c_str(), req.to.c_str());
			verbose.PrintDev("PFThread: moving " + req.from + " to " + req.to + " finished.");
			req.p_download->OnFileMoved();
		}
		else
			mx.Unlock();
	}
}

void PFThread::RequestMove(const std::string& from, const std::string& to, Download* p_handler)
{
	MLock lock(mx);
	if(!started) {
		started = true;
		Start();
	}
	
	lst_movereq.push_back(reqMove(from, to, p_handler));
}

void PartialFile::RequestMove(const std::string& from, const std::string& to, Download* p_handler)
{
	pf_thread.RequestMove(from, to, p_handler);
}

void PartialFile::Close()
{
	if(requests) pf_thread.Cancel(this);
	requests = 0;
	AsyncFile::Close();
}

PartialFile::PartialFile()
{
	p_tiger = 0;
	requests = 0;
	size = 0;
}

bool PartialFile::NeedDownloaders()
{
	return !FileMap::IsComplete();
	//if(p_map) return p_map && !p_map->IsComplete();
	//else return true;
}

bool PartialFile::NeedTigerTree()
{
	return p_tiger == 0 && AsyncFile::Size();
}

void PartialFile::SetTigerTree(const TigerTree& tiger)
{	
	MLock lock(mx);
	
	if(p_tiger) delete p_tiger;
	
	p_tiger = new TigerTree(tiger);
	//if(p_tiger->Validate()) std::cout << "VALID" << std::endl;
	//else std::cout << "INVALID" << std::endl;
	//PrintHex(p_tiger->Root(), 24);
	if(!p_tiger->Save(settings.general.incomplete_folder + "/inf/" + file_name + ".tt")) 
		verbose.Fixme("Can't save tiger tree for " + file_name);
	Validate(0, size);

}

bool PartialFile::GetUnavailable(int64& offset, int64& length, int64 max_len)
{
	if(size)
		return FileMap::GetUnavailable(offset, length, max_len);
	else {
		offset = length = 0;
		max_len = 100 * 1024;
		return true;
	}
}

int64 PartialFile::Size()
{
	return size;
}

bool PartialFile::SetSize(int64 sz)
{
	MLock lock(mx);
	assert(AsyncFile::Size() == 0);
	assert(sz);
//	if(size || sz == 0) return true; //don't change anything
	
//	size = sz;
	
	byte b = 0;
	if(AsyncFile::Write(&b, sz - 1, 1) <= 0) {
		AsyncFile::Close();
		return false;
	}
	
	FileMap::Create(sz);
	size = sz;
	return SaveMap();
//		verb.Fixme("Can't save file map");
//		return false
//	}
/*	try {
		p_map = new FileMap(InfPathName() + ".map", size);
	}
	catch (FileMapError) {
		delete p_map;
		p_map = 0;
		AsyncFile::Close();
		verbose.Fixme("can't create file map");
		return false;
	}
	*/
//	return true;
	
	
}

bool PartialFile::SaveMap()
{
	return FileMap::Save(InfPathName() + ".map");
}

std::string PartialFile::InfPathName()
{
	return settings.general.incomplete_folder + "/inf/" + file_name;
}

bool PartialFile::Create(const std::string& fname, int64 sz)
{
	file_name = fname;
	
	if(!AsyncFile::Open(settings.general.incomplete_folder + "/" + fname, CREATE | WRITE)) {
		verbose.Fixme("can't create partial file");
		return false;
	}
	
	if(sz) SetSize(sz);
	
	return true;
/*	if(AsyncFile::Size() && sz) assert(AsyncFile::Size() == sz);
	if(AsyncFile::Size() == 0 && sz) UpdateSize(sz);
	
	if(!UpdateSize(AsyncFile::Size())) {
			verbose.Fixme("can't set partial size");
			throw PartialFileError();
	}*/
/*	if(size == 0 && sz) {
		if(!SetSize(sz)) {
			verbose.Fixme("can't set partial size");
			throw PartialFileError();
		}
	}
			*/
	
	
/*	if(size && IsFileExists(InfPathName() + ".tt")) {
		verbose.Print("Loading tiger tree for " + fname );
		
		p_tiger = new TigerTree;
		if(p_tiger->Load(InfPathName() + ".tt", size) && p_tiger->Validate()) {
			verbose.Print("Tiger tree for " + name + " succesfully loaded.");
		}
		else {
			delete p_tiger;
			p_tiger = 0;
			verbose.Print("Can't load tiger tree for " + fname);
		}
	}
*/		
}

bool PartialFile::Open(const std::string& fname)
{
	file_name = fname;
	
	if(!AsyncFile::Open(settings.general.incomplete_folder + "/" + fname, WRITE)) {
		verbose.Fixme("can't open partial file");
		return false;
	}
	size = AsyncFile::Size();
	
	if(IsFileExists(InfPathName() + ".map")) {
		FileMap::Load(InfPathName() + ".map");
	}
	else FileMap::Create(size);
	
	if(IsFileExists(InfPathName() + ".tt")) {
		verbose.Print("Loading tiger tree for " + fname );
		
		p_tiger = new TigerTree;
		if(p_tiger->Load(InfPathName() + ".tt", size) && p_tiger->Validate()) {
			verbose.Print("Tiger tree for " + file_name + " succesfully loaded.");
		}
		else {
			delete p_tiger;
			p_tiger = 0;
			verbose.Print("Can't load tiger tree for " + fname);
		}
	}
	
	
	return true;
}

bool PartialFile::IsComplete()
{
	return FileMap::IsComplete() && requests == 0;
}

int PartialFile::Write(const byte* p_buf, int64 offset, int64 length, int64 total)
{
	//we don't want to rewrite valid chunks
	//TODO TEST IT HARD!
	if(AsyncFile::Size() == 0 && total) 
		SetSize(total);
	
	MLock lock(mx);
	assert(size && !IsEmpty());
	for(int64 i = offset; i < offset + length;) {
		//if(p_map->IsChunkValid(i)) continue; //no need to overwrite valid chunk
		int64 right = i + ChunkSize() - i % ChunkSize();
		int64 len = MIN(right - i, offset + length - i);
		if(!IsValid(i, len))
			AsyncFile::Write(p_buf + (i - offset), i, len);
		i += len;
	}
	
	SetPresent(offset, length);
	if(p_tiger) Validate(offset, length);
	SaveMap();
	return 1;
/*	int n = AsyncFile::Write(p_buf, offset, length);
	if(n > 0) {
		p_map->SetPresent(offset, length);
		if(p_tiger) Validate(offset, length);
	}
	
	return n;*/

}

void PartialFile::OnRequestCompleted()
{
}

void PartialFile::Validate(int64 offset, int64 length)
{
//	MLock lock(mx);
	if(p_tiger == 0 || IsEmpty()) return;
	//assert(p_tiger && p_map);
	
	int64 minimal_range = p_tiger->MinimalRange();
	int64 right = offset + length;
	if(right % minimal_range)
		right = right - right % minimal_range + minimal_range;
	
	if(right > size) right = size;
	for(int64 i = offset - offset % minimal_range; i < right; i += minimal_range) {
		int64 len = MIN(minimal_range, right - i);
		assert(len > 0);
		assert(i + len <= size);
		if(IsPresent(i, len) && !IsValid(i, len)) {
			pf_thread.RequestValidation(this, i, len);
		}
	}
}

int PartialFile::MinimalRange() const
{
	if(p_tiger) return p_tiger->MinimalRange();
	else return 0;
		
}
