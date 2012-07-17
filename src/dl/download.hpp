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

#ifndef DL_DOWNLOAD_HPP
#define DL_DOWNLOAD_HPP

#include <stdexcept>
#include <ctime>
#include <memory>

#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>

#include "types.hpp"
#include "../asynctask.hpp"
#include "period.hpp"
#include "../file.hpp"
#include "filemapptr.hpp"
#include "../filemap.hpp"
#include "../asynchash.hpp"
#include "../asynccopy.hpp"
#include "ip.hpp"
#include "guid.hpp"
#include "../share/weakinfo.hpp"
#include "../sourcehost.hpp"
#include "inf.hpp"
#include "states.hpp"
#include "io.hpp"

namespace dl {

class Manager;
class Transfer;

class Download: public boost::enable_shared_from_this<Download>
{
public:
	struct BadStatus: public std::runtime_error
	{
		BadStatus(const char* msg): std::runtime_error(msg) {}
	};

	enum PriorityType {LOW = 0, BELOW, NORMAL, ABOVE, HIGH};

	Download(Manager&, Id);
	~Download();
	dl_state::state_t state() const { return state_; }
	uint priority() const { return priority_; }
	void priority(uint); 
	Id id() const { return id_; }
	share::WeakInfo GetFileInfo() const { return fileInfo_; }
	std::string DefaultURN() const;

	bool hasSource(Guid guid);
	void onGiv(TcpSocketPtr pSock, ip::Endpoint endpoint);
	void Open(const std::string& path);
	void resume();
	void Stop();
	void pause();
	void OnTimer( std::time_t now );
	void cancel();
	void add_source(const SourceHost& host);
	void OnFileSize(file_offset_t size);
	void SaveParams();
	void FileUpdated();
	inf::Download info() const;

private:
	void LoadParams();
	void FileComplete();
	void Hashed(const async_hash::Result&);
	void Copied(const async_copy::Result&);
	void DetachMe();
	void on_transferred();

	std::string InfPath();

	Manager& manager_;
	Id id_;
	share::WeakInfo fileInfo_;
	FileMapPtr pFileMap_;
	dl_state::state_t state_;
	uint priority_;
	File file_;
	util::Period periodSave_;
	async_task::Work work_;
	std::auto_ptr<Transfer> transfer_;
};

} // namespace dl

#endif //DL_DOWNLOAD_HPP

