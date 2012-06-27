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

#include <stdexcept>
#include <algorithm>

#include "uicomparers.hpp"
#include "download.hpp"
#include "uitools.hpp"
#include "share.hpp"

namespace Ui {
namespace Comparers {

bool Download::operator()(DownloadPtr p1, DownloadPtr p2) const
{
	if(!opt_.Forward()) p1.swap(p2);

	const share::FileMetadata& m1 = ShareManager::inst().find_id(p1->file_id());
	const share::FileMetadata& m2 = ShareManager::inst().find_id(p2->file_id());
	
	switch(opt_.SortBy())
	{
		case Tags::name: return m1.title() < m2.title();
		case Tags::size: return m1.size < m2.size;
		case Tags::done: return DownloadProgress(p1) < DownloadProgress(p2);
		case Tags::rate: return p1->AvrRate() < p2->AvrRate();
		case Tags::sources: return p1->CountDownloaders() < p2->CountDownloaders();
		case Tags::priority: return p1->Priority() < p2->Priority();
		default: return m1.title() < m2.title();
	}
}

/*
bool SharedFiles::operator()(share::WeakInfo e1, share::WeakInfo e2) const
{
	if(!opt_.Forward()) std::swap(e1, e2);

	switch(opt_.SortBy())
	{
		case Tags::name: return e1->title() < e2->title();
		case Tags::size: return e1->size < e2->size;
		case Tags::requests: return e1->requests < e2->requests;
		case Tags::hits: return e1->hits < e2->hits;
		default: return e1->title() < e2->title();
	}
}
*/

} //namespace Comparers
} //namespace UiTools
