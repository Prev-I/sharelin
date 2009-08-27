/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2008-2009  Andrey Stroganov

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

#include "dlthread.h"
#include "misc.h"
#include "verbose.h"
#include "download.h"
#include "ttr.h"
#include "asyncfile.h"
#include "tigertree.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

extern Verbose verb;

void DTRequestHashValidation::ProcessRequest()
{
	verb.adv << "DTThread: validating file" << verb.flush;
	
	Hashes::SHA1* p_sha1 = sha1.Empty() ? 0 : new Hashes::SHA1;
	Hashes::TTR* p_ttr = ttr.Empty() ? 0 : new Hashes::TTR;
	Hashes::MD5* p_md5 = md5.Empty() ? 0 : new Hashes::MD5;
	Hashes::ED2K* p_ed2k = ed2k.Empty() ? 0 : new Hashes::ED2K;
	
	download->mx_data_.Lock();
	const std::string file_name = download->file_name_;
	download->mx_data_.Unlock();
	HashFile(file_name.c_str(), 0, p_sha1, p_md5, p_ttr, 0, p_ed2k, 0);
	
	bool valid = false;
	
	if(p_sha1 && *p_sha1 == sha1) valid = true;
	if(p_md5 && *p_md5 == md5) valid = true;
	if(p_ttr && *p_ttr == ttr) valid = true;
	if(p_ed2k && *p_ed2k == ed2k) valid = true;
	
	if(p_sha1) delete p_sha1;
	if(p_ttr) delete p_ttr;
	if(p_ed2k) delete p_ed2k;
	if(p_md5) delete p_md5;
	MLock(download->mx_data_);
	download->integrity_ = valid ? Download::VALID : Download::INVALID;
}

bool DTRequestTigerTreeValidation::Validate(uint64 offset, uint64 length)
{
	TT_CONTEXT ctx;
	tt_init(&ctx);
	byte buf[1024];
	for(uint64 i = offset; i < offset + length; i += 1024) 
	{
		int len = MIN(1024, offset + length - i);
		download->mx_file_.Lock();
		int n = download->file_->Read(buf, i, len);
		download->mx_file_.Unlock();
		if(n <= 0) 
		{
			verb.fix << "Can't validate range. Invalidating" << verb.flush;
			return false;
		}
		tt_update(&ctx, buf, n);
	}
	uint64 ttr[3];
	tt_digest(&ctx, (byte*)ttr);
	
	MLock lock(download->mx_data_);
	assert(!download->tiger_->Empty());		
	if(download->tiger_->IsValidRange(offset, length, ttr)) 
		return true;
	else 
	{
		verb.bas << "Downloaded range " << ToString(offset) << "-" <<
				ToString(offset + length - 1) <<
				" is invalid. Will be redownloaded." << verb.flush;
		return false;
	}
}

void DTRequestTigerTreeValidation::ProcessRequest()
{
	//we may have no fragment to validate
	FileMap::Ptr file_map = download->file_map_;
	
	uint64 offset, length;
	while(file_map->GetForValidation(offset, length))
	{
		bool valid = Validate(offset, length);
		file_map->SetValid(offset, length, valid);
	}
}

void DTRequestMove::ProcessRequest()
{
	struct error{};
	download->mx_data_.Lock();
	std::string from_name = download->file_name_;
	download->mx_data_.Unlock();
	verb.bas << "Moving file: " << from_name << " to " << name << verb.flush;
	try 
	{
	int f = open((name + ".tmp").c_str(), O_CREAT | O_WRONLY);
	
	if(f < 0) 
	{
		verb.bas << "Can't open file" << name << verb.flush;
		throw error();
	}
	
	if(fchmod(f, S_IRUSR | S_IWUSR) == -1) 
	{
		verb.bas << "Can't set file permissions for: " << name << verb.flush;
		throw error();
	}
		
	const int BUF_SIZE = 64 * 1024;
	char buf[BUF_SIZE];
	const int64 size = download->file_->Size();
	for(int64 i = 0; i < size; i += BUF_SIZE) 
	{
		int len = MIN(BUF_SIZE, size - i);
		if(download->file_->Read((byte*)buf, i, len) < 0) 
		{
			verb.bas << "Read error: " << from_name << verb.flush;
			throw error();
		}
	
		if(write(f, buf, len) < 0) {
			verb.bas << "Write error: " << name << verb.flush;
			throw error();
		}
	}
	close(f);
	
	rename((name + ".tmp").c_str(), name.c_str());
	std::string temp_name = from_name;
	MLock lock(download->mx_file_);
	//TODO: Close partial file here
	if(!download->file_->Assign(name)) 
	{
		verb.bas << "Can't attach file: " << name << verb.flush;
		throw error();
	}
	
	unlink(temp_name.c_str());
	
	}
	catch (error) 
	{	
		verb.bas << "There were errors during moving of the file: " << name << verb.flush;
		return;
	}
	
	verb.bas << "File " << name << " has been successfully moved. " << verb.flush;
	
}

DLThread::DLThread()
{
	started = false;
}

void DLThread::Cancel(Download* p)
{
	MLock lock(mx);
	for(std::list<DTRequest*>::iterator i = requests.begin(); i != requests.end();) 
	{
		if((*i)->download == p) 
			i = requests.erase(i);
		else i++;
	}
}

void DLThread::AddRequest(DTRequest* p)
{
	MLock lock(mx);
	
	if(!started) 
	{
		started = true;
		Start();
	}
	
	p->download->thread_jobs_++;
	
	requests.push_back(p);
	
}

void DLThread::RequestTigerTreeValidation(Download* dl)
{
	DTRequestTigerTreeValidation* p = new DTRequestTigerTreeValidation;
	p->download = dl;
	AddRequest(p);
}

void DLThread::RequestMove(Download* dl, const std::string& name)
{
	DTRequestMove* p = new DTRequestMove;
	p->download = dl;
	p->name = name;
	AddRequest(p);
}

void DLThread::RequestHashValidation(Download* dl, const Hashes::SHA1& sha1, const Hashes::TTR& ttr, const Hashes::MD5& md5, const Hashes::ED2K& ed2k)
{
	DTRequestHashValidation* p = new DTRequestHashValidation;
	p->download = dl;
	p->sha1 = sha1;
	p->ttr = ttr;
	p->md5 = md5;
	p->ed2k = ed2k;
	AddRequest(p);
}

void DLThread::Run()
{
	verb.adv << "Thread " << pthread_self() << ": PartialFile" << verb.flush;
	
	while(true) {
		usleep(100 * 1000);
		
		DTRequest* p_rq = 0;
		
		mx.Lock();
		if(!requests.empty()) 
		{
			p_rq = requests.front();
			requests.pop_front();
		}
		mx.Unlock();
		
		if(p_rq) 
		{
			p_rq->ProcessRequest();
			MLock lock(mx);
			p_rq->download->thread_jobs_--;
			delete p_rq;
		}
	}
}
