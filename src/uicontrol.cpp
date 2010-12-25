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

#include <fstream>

#include <boost/shared_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/algorithm/string.hpp>

#include "uicontrol.hpp"
#include "ui/command.hpp"
#include "ui/template.hpp"
#include "uicommons.hpp"
#include "identity.hpp"
#include "g2node.hpp"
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
#include "history.hpp"
#include "filesystem.hpp"
#include "sharemanager.hpp"
#include "ui/prefs.hpp"
#include "uiserver.hpp"
#include "uicomparers.hpp"
#include "trafmanager.hpp"
#include "g2handshake.hpp"
#include "updateswatch.hpp"

using boost::lexical_cast;
using boost::starts_with;
using boost::istarts_with;
using FileSystem::FileName;
using FileSystem::IsRegularFile;
using FileSystem::ScanDirectory;
using FileSystem::FileSize;
using FileSystem::Unlink;
using namespace Ui;

typedef boost::shared_ptr<Search::Searcher> SearcherPtr;

