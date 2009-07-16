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

extern Settings settings;

const uint64 default_size = 256 * 1024;
class PFRequest {
public:
	PartialFile* p_partial;
	virtual void ProcessRequest() = 0;
};

class PFRequestTigerTreeValidation: public PFRequest {
	void Validate(uint64 offset, uint64 length);
public:
	void ProcessRequest();
};

class PFRequestMove: public PFRequest {
public:
	std::string name;
	void ProcessRequest();
};

class PFRequestHashValidation: public PFRequest {
public:
	Hashes::SHA1 sha1;
	Hashes::MD5 md5;
	Hashes::TTR ttr;
	Hashes::ED2K ed2k;
	void ProcessRequest();
};

void PFRequestHashValidation::ProcessRequest()
{
	verb.adv << "PFThread: validating file" << verb.flush;
	
	Hashes::SHA1* p_sha1 = sha1.Empty() ? 0 : new Hashes::SHA1;
	Hashes::TTR* p_ttr = ttr.Empty() ? 0 : new Hashes::TTR;
	Hashes::MD5* p_md5 = md5.Empty() ? 0 : new Hashes::MD5;
	Hashes::ED2K* p_ed2k = ed2k.Empty() ? 0 : new Hashes::ED2K;
	
	HashFile(p_partial->FullName().c_str(), 0, p_sha1, p_md5, p_ttr, 0, p_ed2k, 0);
	
	bool valid = false;
	
	if(p_sha1 && *p_sha1 == sha1) valid = true;
	if(p_md5 && *p_md5 == md5) valid = true;
	if(p_ttr && *p_ttr == ttr) valid = true;
	if(p_ed2k && *p_ed2k == ed2k) valid = true;
	
	if(p_sha1) delete p_sha1;
	if(p_ttr) delete p_ttr;
	if(p_ed2k) delete p_ed2k;
	if(p_md5) delete p_md5;
	
	p_partial->OnValidationResult(0, p_partial->Size(), valid);
}

bool PFRequestTigerTreeValidation::Validate(uint64 offset, uint64 length)
{
	TT_CONTEXT ctx;
	tt_init(&ctx);
	byte buf[1024];
	//std::cout << "READING: " << req.offset << " " << req.length<< " " << p_partial->Size() << std::endl;
	for(uint64 i = offset; i < offset + length; i += 1024) 
	{
		int len = MIN(1024, offset + length - i);
		int n = p_partial->file_->Read(buf, i, len);
		if(n <= 0) 
		{
			verb.fix << "Can't validate range. Invalidating" << verb.flush;
			return false;
		}
		tt_update(&ctx, buf, n);
	}
	uint64 ttr[3];
	tt_digest(&ctx, (byte*)ttr);
			
			
	TigerTree& tt = p_partial->tiger;
	assert(!tt.Empty());
		
	if(tt.IsValidRange(offset, length, ttr)) 
		return true;
	else 
	{
		verb.bas << "Downloaded range " << ToString(offset) << "-" <<
				ToString(offset + length - 1) <<
				" is invalid. Will be redownloaded." << verb.flush;
		return false;
	}
}

void PFRequestTigerTreeValidation::ProcessRequest()
{
	//we may have no fragment to validate
	FileMapPtr file_map = p_partial->file_map_;
	
	while(file_map->Status() & CS_FULL) 
	{
		UnverifiedChunk chunk = file_map->GetUnverifiedChunk();
		if(!chunk.Empty())
		{
			chunk.Validate( Validate(chunk.Offset(), chunk.Length()) );
			file_map->SetChunk(chunk);	
		}
		else
			verb.fix << "Else at PFRequestTigerTreeValidation::ProcessRequest(). Shouldn't be here" << verb.flush;	
	}
}

void PFRequestMove::ProcessRequest()
{
	struct error{};
	verb.bas << "Moving file: " << p_partial->file_name << " to " << name << verb.flush;
	//assert(p_file->AsyncFile::Mode() & AsyncFile::READ);
	try {
	int f = open((name + ".tmp").c_str(), O_CREAT | O_WRONLY);
	
	if(f < 0) {
		verb.bas << "Can't open file" << name << verb.flush;
		throw error();
	}
	
	if(fchmod(f, S_IRUSR | S_IWUSR) == -1) {
		verb.bas << "Can't set file permissions for: " << name << verb.flush;
		throw error();
	}
		
	const int BUF_SIZE = 64 * 1024;
	char buf[BUF_SIZE];
	const int64 size = p_partial->Size();
	for(int64 i = 0; i < size; i += BUF_SIZE) {
		int len = MIN(BUF_SIZE, size - i);
		if(p_partial->Read((byte*)buf, i, len) < 0) {
			verb.bas << "Read error: " << p_partial->file_name << verb.flush;
			throw error();
		}
	
		if(write(f, buf, len) < 0) {
			verb.bas << "Write error: " << name << verb.flush;
			throw error();
		}
	}
	close(f);
	
	rename((name + ".tmp").c_str(), name.c_str());
	std::string temp_name = p_partial->FullName();
	MLock lock(p_partial->mx);
	//TODO: Close partial file here
	if(!p_partial->AsyncFile::Assign(name)) {
		verb.bas << "Can't attach file: " << name << verb.flush;
		throw error();
	}
	
	std::cout << "Unlinking: " << temp_name << std::endl;
	unlink(temp_name.c_str());
	
	}catch (error) {	
		p_partial->moving = false;
		return;
	}
	
	verb.bas << "File " << name << " has been successfully moved. " << verb.flush;
	
	p_partial->moving = false;
}

class PFThread: public Thread {
	Mutex mx;
	std::list <PFRequest*> requests;
	void Run();
	bool started;
	void AddRequest(PFRequest* p);
public:
	void RequestTigerTreeValidation(PartialFile* p_partial, int64 offset, int64 length);
	void RequestMove(PartialFile* p_partial, const std::string& name);
	void RequestHashValidation(PartialFile* p_partial, const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k);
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
	for(std::list<PFRequest*>::iterator i = requests.begin(); i != requests.end();) {
		if((*i)->p_partial == p) i = requests.erase(i);
		else i++;
	}
	
}

void PFThread::AddRequest(PFRequest* p)
{
	MLock lock(mx);
	
	if(!started) {
		started = true;
		Start();
	}
	
	p->p_partial->requests++;
	
	requests.push_back(p);
	
}

void PFThread::RequestTigerTreeValidation(PartialFile* p_partial)
{
	PFRequestTigerTreeValidation* p = new PFRequestTigerTreeValidation;
	p->p_partial = p_partial;
	AddRequest(p);
}

void PFThread::RequestMove(PartialFile* p_partial, const std::string& name)
{
	PFRequestMove* p = new PFRequestMove;
	p->p_partial = p_partial;
	p->name = name;
	AddRequest(p);
}

void PFThread::RequestHashValidation(PartialFile* p_partial, const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k)
{
	PFRequestHashValidation* p = new PFRequestHashValidation;
	p->p_partial = p_partial;
	p->sha1 = sha1;
	p->ttr = ttr;
	p->md5 = md5;
	p->ed2k = ed2k;
	AddRequest(p);
}

void PFThread::Run()
{
	verb.adv << "Thread " << pthread_self() << ": PartialFile" << verb.flush;
	
	while(true) {
		usleep(100 * 1000);
		
		PFRequest* p_rq = 0;
		
		mx.Lock();
		if(!requests.empty()) {
			p_rq = requests.front();
			requests.pop_front();
		}
		mx.Unlock();
		
		if(p_rq) {
			p_rq->ProcessRequest();
			p_rq->p_partial->requests--;
			delete p_rq;
		}
	}
}

PartialFile::PartialFile():
		broken_(false), size_needed_(false), requests_(0)
{
	file_map_ = FileMapPtr(new FileMap);
	tiger_.reset(new TigerTree);
}

int PartialFile::Status()
{
	MLock lock(mx);
	
	if(broken) return BROKEN;
	
	switch(file_map_->Status())
	{
		case CS_VALID: return VALID;
		case CS_INVALID: return INVALID;
		case CS_FULL: return UNKNOWN;
		default: return INCOMPLETE;
	}
}

bool PartialFile::Init(const std::string& name)
{
	name_ = name;
	broken_ = false;
	if(!file_->Open(name_, AF_WRITE | AF_READ)) 
	{
		verb.fix << "can't open partial file" << verb.flush;
		broken_ = true;
		return false;
	}
	
	size_ = file_->Size();
	if(size_) 
		file_map_->Init(size_);
	
	return true;
}

FileMapPtr PartialFile::GetFileMap()
{
	return file_map_;
}

void PartialFile::~PartialFile()
{
	if(Busy()) pf_thread.Cancel(this);
	file_->Close();
}

bool PartialFile::SetSize(uint64 sz)
{
	MLock lock(mx);
	if(size_ || sz == 0) 
		return false;

	byte b = 0;
	if(p_file_->Write(&b, sz - 1, 1) <= 0) 
	{
		broken_ = true;
		p_file_->Close();
		return false;
	}
	size_ = sz;
	
	file_map_->Init(size_);
	return true;
}

bool PartialFile::NeedTigerTree()
{
	MLock lock(mx_);
	return tiger_->Empty() && !need_size_ && !ttr_.Empty();
}

bool PartialFile::NeedTTR()
{
	MLock lock(mx_);
	return ttr_.Empty();
}

void PartialFile::SetTTR(const Hashes::TTR& ttr)
{
	MLock lock(mx_);
	ttr_ = ttr;
}

bool PartialFile::NeedSize()
{
	MLock lock(mx_);
	return size_needed_;
}

void PartialFile::SetTigerTree(const byte* buf, size_t len)
{	
	MLock lock(mx_);
	const size_t tiger_block = 24;
	if(!tiger_->Empty() || len % tiger_block || file_->Size() == 0 || ttr_.Empty()) 
		return;
	
	tiger_->Init(file_->Size(), DEFAULT_TIGER_DEPTH);
	if(tiger_->Set(buf, len) && ttr_ == tiger_->Get())
		pf_thread.RequestValidation(this);
	else
		tiger_->Clear();
}

void PartialFile::SetTigerTree(const ByteVector& bytes)
{
	MLock lock(mx_);
	const size_t tiger_block = 24;
	if(!tiger_->Empty() || len % tiger_block || file_->Size() == 0 || ttr_.Empty()) 
		return;
	
	if(tiger_->FromBytes(bytes, size_) && ttr_ == tiger_->Get())
	{
		file_map_->SetVerificationSize(tiger_->MinimalRange());
		pf_thread.RequestValidation(this);
	}
	else
		tiger_->Clear();	
}

void PartialFile::GetTigerTree(ByteVector& v)
{
	MLock lock(mx_);
	tiger_->ToBytes(v);
	return v;
}

bool PartialFile::NeedSources()
{
	MLock lock(mx_);
	return file_map_->Status() & CS_EMPTY;
}

void PartialFile::Move(const std::string& name)
{
	MLock lock(mx_);
	moving = true;
	pf_thread.RequestMove(this, name);

}

bool PartialFile::Busy() const
{
	MLock lock(mx_);
	return requests_;
}

IncompleteChunk PartialFile::GetIncompleteChunk()
{
	MLock lock(mx_);
	return file_map_->GetIncompleteChunk();
}
	
void PartialFile::SetChunk(const IncompleteChunk& c)
{
	MLock lock(mx_);
	file_map_->SetChunk(c);
	if(file_map_->Status() & CS_FULL)
		pf_thread.RequestTigerTreeValidation(this);
}

IncompleteChunk PartialFile::SuggestIncompleteChunk(uint64 offset, uint64 length)
{
	MLock lock(mx_);
	return file_map_->SuggestIncompleteChunk();
}

void PartialFile::Write(const byte* buf, uint64 offset, uint64 length)
{
	MLock lock(mx_);
	if(file_->Write(buf, offset, length) <= 0)
		broken_ = true;
	else
		file_map_->SetFull(offset, length, true);
}

void PartialFile::CancelPart(uint64 offset, uint64 length)
{
	file_map_->SetPresent(offset, length, false);
}

void PartialFile::GetEmptyPart(uint64& offset, uint64& length, const FileRangeList& ranges)
{
	file_map_->GetEmptyPart(offset, length, default_size, ranges);
}

bool PartialFile::AllowRange(uint64 offset, uint64 length)
{
	return file_map_->AllowEmptyPart();
}

	