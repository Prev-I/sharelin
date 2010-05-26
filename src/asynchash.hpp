/* 
    Sharelin - BSD/Linux terminal gnutella2-client
    Copyright (C) 2010  Andrey Stroganov <savthe@gmail.com>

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

#ifndef ASYNCHASH_HPP
#define ASYNCHASH_HPP

#include "asynctask.hpp"
#include "hashes.hpp"
#include "types.hpp"
#include "sharedfile.hpp"
#include "filerange.hpp"

class AsyncHash: public AsyncTask
{
public:
	enum StatusType {GOOD, FILE_ERROR};
	AsyncHash(SharedFile file, Hashes::Mask::Type mask, FileRange range);
	virtual void Run();
	Hashes::SHA1 GetSHA1() const { return sha1_; }
	Hashes::TTR GetTTR() const { return ttr_; }
	Hashes::MD5 GetMD5() const { return md5_; }
	Hashes::ED2K GetED2K() const { return ed2k_; }
	StatusType Status() const { return status_; }
	bool Good() const { return status_ == GOOD; }

private:
	SharedFile file_;
	Hashes::Mask::Type mask_;
	FileRange range_;
	Hashes::SHA1 sha1_;
	Hashes::TTR ttr_;
	Hashes::MD5 md5_;
	Hashes::ED2K ed2k_;
	StatusType status_;
};


#endif //ASYNCHASH_HPP

