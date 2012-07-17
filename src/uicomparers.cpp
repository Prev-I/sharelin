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
#include "uitools.hpp"

namespace Ui {
namespace Comparers {

bool Download::operator()(dl::inf::Download p1, dl::inf::Download p2) const
{
	if(!opt_.Forward()) std::swap(p1, p2);

	switch(opt_.SortBy())
	{
		case Tags::name: return p1.f.title() < p2.f.title();
		case Tags::size: return p1.f.size < p2.f.size;
		case Tags::done: return DownloadProgress(p1.file_map) < DownloadProgress(p2.file_map);
		case Tags::rate: return p1.rate < p2.rate;
		case Tags::sources: return p1.downloaders.size() < p2.downloaders.size();
		case Tags::priority: return p1.priority < p2.priority;
		default: return p1.f.title() < p2.f.title();
	}
}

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

} //namespace Comparers
} //namespace UiTools
