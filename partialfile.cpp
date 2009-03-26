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
		reqMove(PartialFile* p, const std::string& name_): p_partial(p), name(name_) {}
		PartialFile* p_partial;
		std::string name;
	};
	
	Mutex mx;
	std::list <reqValidation> lst_vreq;
	std::list <reqMove> lst_Movereq;
	void Run();
	bool started;

public:
	void RequestValidation(PartialFile* p_partial, int64 offset, int64 length);
	void RequestMove(PartialFile* p_partial, const std::string& name);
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
			//std::cout << "READING: " << req.offset << " " << req.length<< " " << p_partial->Size() << std::endl;
			for(int64 i = req.offset; i < req.offset + req.length; i += 1024) {
				int len = MIN(1024, req.offset + req.length - i);
				int n = p_partial->Read(buf, i, len);
				assert(n > 0);
				tt_update(&ctx, buf, n);
			}
			uint64 ttr[3];
			tt_digest(&ctx, (byte*)ttr);
			
			
			TigerTree& tt = p_partial->tiger;
			assert(!tt.Empty());
			
			std::string s = "PFThread: " + p_partial->file_name + " range: " + 
					itos64(req.offset) + "-" + itos(req.offset + req.length - 1);
			
			if(tt.IsValidRange(req.offset, req.length, ttr)) {
				p_partial->OnValidationResult(req.offset, req.length, true);
				//p_partial->SetValid(req.offset, req.length);
				
				//this is if we didn't have a map: restore it
				//p_partial->SetPresent(req.offset, req.length);
				
				//p_partial->SaveMap();
				s += " valid.";
			}
			else {
				s += " invalid.";
				verb.bas << "Downloaded range " << itos64(req.offset) << "-" <<
						itos64(req.offset + req.length - 1) <<
						" is invalid. Will be redownloaded." << verb.flush;
				p_partial->OnValidationResult(req.offset, req.length, false);
//				p_partial->SetPresent(req.offset, req.length, false);
			}
			s += " Requests left: " + itos(p_partial->requests-1);
			verb.dev << s << verb.flush;
			p_partial->requests--;
			p_partial->OnRequestCompleted();
		}
		else if(!lst_Movereq.empty()) {
			reqMove req = lst_Movereq.front();
			lst_Movereq.pop_front();
			mx.Unlock();
			if(req.p_partial->AsyncFile::Rename(req.name))
				std::cout << "MOVE OK" << std::endl;
			else 
				std::cout << "MOVE FAILED" << std::endl;
			req.p_partial->moving = false;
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
		}
		else
			mx.Unlock();
	}
}

bool PartialFile::Moving()
{
	return moving;
}

void PFThread::RequestMove(PartialFile* p_partial, const std::string& name)
{
	MLock lock(mx);
	if(!started) {
		started = true;
		Start();
	}
	
	lst_Movereq.push_back(reqMove(p_partial, name));
}

void PartialFile::Move(const std::string& name)
{
	moving = true;
	pf_thread.RequestMove(this, name);
}

void PartialFile::Close()
{
	if(requests) pf_thread.Cancel(this);
	requests = 0;
	AsyncFile::Close();
}

PartialFile::PartialFile()
{
	requests = 0;
	moving = false;
	chunks_save = 0;
	//size = 0;
}

bool PartialFile::NeedTigerTree()
{
	return tiger.Empty() && AsyncFile::Size();
}

void PartialFile::SetTigerTree(const TigerTree& tt)
{	
	MLock lock(mx);
	
	tiger = tt;
	//p_tiger = new TigerTree(tiger);
	//if(p_tiger->Validate()) std::cout << "VALID" << std::endl;
	//else std::cout << "INVALID" << std::endl;
	//PrintHex(p_tiger->Root(), 24);
	if(!tiger.Save(settings.general.incomplete_folder + "/inf/" + file_name + ".tt")) 
		verb.fix << "Can't save tiger tree for " << file_name << verb.flush;
	SetTigerHeight(tt.Height());
	//Validate(0, Size());

}

bool PartialFile::GetUnavailable(int64& offset, int64& length, int64 max_len)
{
	if(Size())
		return FileMap::GetUnavailable(offset, length, max_len);
	else {
		offset = length = 0;
		max_len = 100 * 1024;
		return true;
	}
}

void PartialFile::OnValidationResult(uint64 offset, uint64 length, bool result)
{
	//assert(!result);
	MLock lock(mx);
//	std::cout << "SETTING VALID: ";
	for(int i = offset; i < offset + length; i += CHUNK_SIZE) {
//		std::cout << i / CHUNK_SIZE << " ";
		UpdateChunk(i / CHUNK_SIZE, result ? CS_VALID : CS_INVALID);
		
	}
	
	SaveMap();
//	std::cout << std::endl;
}

int64 PartialFile::Size()
{
	
	return AsyncFile::Size();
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
	//size = sz;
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

bool PartialFile::Verified()
{
	return FileMap::Verified() && requests == 0;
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
	
	if(!AsyncFile::Open(settings.general.incomplete_folder + "/" + fname, AsyncFile::WRITE | AsyncFile::CREATE | AsyncFile::READ)) {
		verb.fix << "can't create partial file" << verb.flush;
		return false;
	}
	
	if(sz) SetSize(sz);
	
	return true;
}


bool PartialFile::Open(const std::string& fname, int mode)
{
	file_name = fname;
	
	if(!AsyncFile::Open(settings.general.incomplete_folder + "/" + fname, mode)) {
		verb.fix << "can't open partial file" << verb.flush;
		return false;
	}
//	size = AsyncFile::Size();
	
	if(IsFileExists(InfPathName() + ".map")) {
		FileMap::Load(InfPathName() + ".map");
	}
	else FileMap::Create(Size());
	
	if(IsFileExists(InfPathName() + ".tt")) {
		verb.bas << "Loading tiger tree for " + fname << verb.flush;
		
//		p_tiger = new TigerTree;
		if(tiger.Load(InfPathName() + ".tt", Size())) {
			verb.bas << "Tiger tree for " << file_name << " succesfully loaded." << verb.flush;
			SetTigerHeight(tiger.Height());

		}
		else {
			verb.bas << "Can't load tiger tree for " << fname << verb.flush;
		}
	}
	
	
	return true;
}

int PartialFile::Write(const byte* p_buf, int64 offset, int64 length, int64 total)
{
	//we don't want to rewrite valid chunks
	//TODO TEST IT HARD!
	if(AsyncFile::Size() == 0 && total) 
		SetSize(total);
	
	MLock lock(mx);
	assert(Size() && !FileMap::Empty());
	for(int64 i = offset; i < offset + length;) {
		//if(p_map->IsChunkValid(i)) continue; //no need to overwrite valid chunk
		int64 right = i + ChunkSize() - i % ChunkSize();
		int64 len = MIN(right - i, offset + length - i);
		if(!IsValid(i, len))
			AsyncFile::Write(p_buf + (i - offset), i, len);
		i += len;
	}
	
	SetPresent(offset, length);
	if(!tiger.Empty()) Validate(offset, length);
	SaveMap();
	return 1;
/*	int n = AsyncFile::Write(p_buf, offset, length);
	if(n > 0) {
		p_map->SetPresent(offset, length);
		if(p_tiger) Validate(offset, length);
	}
	
	return n;*/

}

FileFragment::FileFragment()
{
	p_file = 0;
	data = new byte[CHUNK_SIZE];
	data_offset = 0;
}

void FileFragment::Cancel()
{
	if(p_file) p_file->CancelFragment(this);
	current_chunk = 0;
	last_chunk = 0;
	last_chunk_size = 0;
	skip = 0;
	p_file = 0;
}

FileFragment::~FileFragment()
{
	//Give up
	Cancel();
	delete[] data;
}

int FileFragment::WriteBuffer(const byte* p_buf, int len)
{
	assert(p_file);
	const int cur_chunk_size = current_chunk < last_chunk ? CHUNK_SIZE : last_chunk_size;
	const int space_left = cur_chunk_size - data_offset;
	const int amount = MIN(space_left, len);
	memcpy(data + data_offset, p_buf, amount);
	data_offset += amount;
	if(data_offset == cur_chunk_size) {
	//	std::cout << "WRITING" << std::endl;
		p_file->OnChunk(current_chunk, data);
		data_offset = 0;
		++current_chunk;
	}
	return amount;
	
}

void FileFragment::Reset()
{
	current_chunk = 0;
	last_chunk = 0;
	last_chunk_size = 0;
	p_file = 0;
}

uint64 FileFragment::Offset()
{
	return uint64(first_chunk) * CHUNK_SIZE;
}

uint64 FileFragment::Length()
{
	uint64 x = uint64(last_chunk - first_chunk) * CHUNK_SIZE + last_chunk_size;
	return x;
}

bool FileFragment::Write(const byte* p_buf, int len)
{
	if(skip) {
		int min = MIN(skip, len);
		skip -= min;
		len -= min;
		p_buf += min;
	}
	
	int i = 0;
	while(i < len && current_chunk <= last_chunk) {
		i += WriteBuffer(p_buf + i, len - i);
	}
	
	/*if(current_chunk > last_chunk) {
		int skip = MIN(skip_right, len - i);
		skip_right -= skip;
		len -= skip + i;
		if(len) 
			verb.fix << "Downloaded length more than requested" << verb.flush;
	}*/

	return len - i == 0;
}

bool FileFragment::ForceRange(uint64 left, uint64 right)
{
	assert(p_file);
	p_file->CancelFragment(this);
	return p_file->ForceRange(this, left, right);
}

void FileFragment::Set(PartialFile* p_file_, int first_chunk_, int last_chunk_, uint16 last_chunk_size_, int skip_)
{
	p_file = p_file_;
	first_chunk = first_chunk_;
	last_chunk = last_chunk_;
	last_chunk_size = last_chunk_size_;
	skip = skip_;
	data_offset = 0;
	current_chunk = first_chunk;
}

bool PartialFile::ForceRange(FileFragment* p_fragment, uint64 left, uint64 right)
{
	MLock lock(mx);

	int first_chunk;
	int last_chunk;
	
	if(ChunksRange(left, right, first_chunk, last_chunk) == 0 ) return false;
	if(last_chunk - first_chunk > 16) return false;
	
	for(int i = first_chunk; i <= last_chunk; i++) {
		if(TestChunk(i) & (CS_ACTIVE | CS_FULL | CS_VALID)) 
			return false;
	}
	
	p_fragment->Set(this, first_chunk, last_chunk, ChunkSize(last_chunk), uint64(first_chunk) * CHUNK_SIZE - left);
	
	return true;
}

void PartialFile::OnChunk(int nchunk, const byte* data)
{
	MLock lock(mx);
	if(TestChunk(nchunk) != CS_ACTIVE) {
		std::cout << "ASSERT: " << nchunk << std::endl << std::flush;
		assert(0);
	}
	AsyncFile::Write(data, nchunk * CHUNK_SIZE, ChunkSize(nchunk));
	UpdateChunk(nchunk, CS_FULL);
	
	if(++chunks_save == 64) {
		chunks_save = 0;
		SaveMap();
	}
}

bool PartialFile::NeedDownloaders()
{
	return FileMap::Has(CS_EMPTY | CS_INVALID);
}

void PartialFile::CancelFragment(FileFragment* p)
{
	MLock lock(mx);
	
	for(int i = p->current_chunk; i <= p->last_chunk; i++){
		assert(TestChunk(i) == CS_ACTIVE);
		UpdateChunk(i, CS_EMPTY);
	}
}

int PartialFile::ChunksRange(uint64 left, uint64 right, int& first_chunk, int& last_chunk)
{
	first_chunk = left / CHUNK_SIZE + (left % CHUNK_SIZE ? 1 : 0);
	last_chunk = right / CHUNK_SIZE;
	
	if(last_chunk > CountChunks()) return 0;
	if(first_chunk >= last_chunk) return 0;
	
	if(last_chunk * CHUNK_SIZE + ChunkSize(last_chunk) > right) last_chunk--;
	assert(last_chunk * CHUNK_SIZE + ChunkSize(last_chunk) <= right);
	return last_chunk - first_chunk + 1;
}

bool PartialFile::RequestEmptyFragment(FileFragment& fragment)
{
	MLock lock(mx);
	fragment.Reset();
	int first_chunk, last_chunk;
	if(fragment.ranges.empty()) {
		 if(!RandomEmptyRange(first_chunk, last_chunk))
			return false;
	}
	else {
		std::map<uint64, uint64>::iterator it_range;
		for(it_range = fragment.ranges.begin(); it_range != fragment.ranges.end(); it_range++) {
			//if bad range
			if(!ChunksRange(it_range->first, it_range->second, first_chunk, last_chunk)) 
				continue;
			
			//set first_chunk to needed chunk
			int i;
			for(i = first_chunk; i <= last_chunk; i++) {
				if(TestChunk(i) & (CS_EMPTY | CS_INVALID)) {
					first_chunk = i;
					break;
				}
			}
			
			//no needed found
			if(i > last_chunk) continue;
			
			//set last_chunk now. First chunk is good
			while( (i <= last_chunk) && (TestChunk(i) & (CS_EMPTY | CS_INVALID)) && (i - first_chunk < 8) )
				i++;
						
			last_chunk = i - 1;
			
			break;
		}
		
		//no needed ranges found
		return false;
	}
	
	fragment.Set(this, first_chunk, last_chunk, ChunkSize(last_chunk), 0);
	for(int i = first_chunk; i <= last_chunk; i++) {
		assert(TestChunk(i) == CS_EMPTY || TestChunk(i) == CS_INVALID);
		UpdateChunk(i, CS_ACTIVE);
	}
	
	return true;
}

void PartialFile::OnRequestCompleted()
{
}

void PartialFile::RequestValidation(uint64 left, uint64 right)
{
	pf_thread.RequestValidation(this, left, right - left);
}

void PartialFile::Validate(int64 offset, int64 length)
{
//	MLock lock(mx);
	if(tiger.Empty() || FileMap::Empty()) return;
	//assert(p_tiger && p_map);
	
	int64 minimal_range = tiger.MinimalRange();
	int64 right = offset + length;
	if(right % minimal_range)
		right = right - right % minimal_range + minimal_range;
	
	if(right > Size()) right = Size();
	for(int64 i = offset - offset % minimal_range; i < right; i += minimal_range) {
		int64 len = MIN(minimal_range, right - i);
		assert(len > 0);
		assert(i + len <= Size());
		if(IsPresent(i, len) && !IsValid(i, len)) {
			pf_thread.RequestValidation(this, i, len);
		}
	}
}

int PartialFile::MinimalRange() const
{
	return tiger.Empty() ? 0 : tiger.MinimalRange();
}
