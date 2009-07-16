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
#ifndef PARTIALFILE_H
#define PARTIALFILE_H

#include <boost/shared_ptr.hpp>
#include <boost/scoped_ptr.hpp>
#include "thread.h"
#include "hashes.h"
#include <string>
#include "filemap.h"

class TigerTree;
class AsyncFile;

typedef boost::shared_ptr<FileMap> FileMapPtr;

class PartialFile
{
	friend class PFRequestTigerTreeValidation;
	friend class PFRequestMove;
	friend class PFRequestHashValidation;
	friend class PFThread;

	typedef boost::scoped_ptr<TigerTree> TigerTreePtr;
	typedef boost::scoped_ptr<AsyncFile> AsyncFilePtr;
	
	Mutex mx_;
	FileMapPtr file_map_;
	TigerTreePtr tiger_;
	AsyncFilePtr file_;
	std::string name_;
	uint64 size_;
	bool broken_;
	int requests_;
	Hashes::TTR ttr_;
	
public:
	enum StatusType {UNKNOWN, VALID, INVALID, INCOMPLETE, BROKEN};
	PartialFile();
	~PartialFile();
	
	bool Init(const std::string& name);
	
	bool NeedTigerTree();
	bool NeedSize();
	bool NeedTTR();
	bool NeedSources();
	
	void SetTTR(const Hashes::TTR& ttr);
	Hashes::TTR GetTTR();
	void SetTigerTree(const ByteVector& v);
	void GetTigerTree(ByteVector& v);
	bool SetSize(uint64 sz);
	FileMapPtr GetFileMap();
	void Close();
	void CancelPart(uint64 offset, uint64 length);
	void GetEmptyPart(uint64& offset, uint64& length, const FileRangeList& ranges);
	bool AllowPart(uint64 offset, uint64 length);
	
	void Move(const std::string& name);
	void Write(const byte* buf, uint64 offset, uint64 length);
	
	bool Busy() const;
	StatusType Status();
};

#endif //PARTIALFILE_H
