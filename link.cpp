#include "misc.h"
#include <map>
#include "link.h"
#include <iostream>
#include "download.h"

enum HashType {UNKNOWN = 0, ED2K, SHA1, BP, TTR, MD5};

HashType GetHashType(const std::string& str);

bool TranslateLink(std::string link, DownloadRequest& req)
{
	link = DecodeURL(link);
	if(LeftMatchNoCase(link, "ed2k://")) return FromEd2k(link, req);
	else if(LeftMatchNoCase(link, "magnet:?")) return FromMagnet(link, req);
	
	return false;
}

/*bool Link::FromString(std::string url)
{
	std::cout << "ENCODED: " << url << std::endl;
	url = DecodeURL(url);
	std::cout << "DECODED: " << url << std::endl;
	if(ToLower(url).find("ed2k://") == 0) return FromStringEd2k(url);
	else if (ToLower(url).find("magnet:?") == 0) return FromStringMagnet(url);
	
	return false;
}*/

bool FromEd2k(const std::string& str, DownloadRequest& req)
{
	if(!LeftMatchNoCase(str, "ed2k://|file|") ) return false;
	
	std::vector <std::string> parts;
	SplitStr(str.substr(13), parts, '|');
	std::cout << "ED: " << str.substr(13) << std::endl;
	std::cout << "PARTS: " << parts.size() << std::endl;
	if(parts.size() < 3) return false;
	
	if(parts[2].size() != 32) return false;
	
	req.base_name = parts[0];
	req.size = atoll(parts[1].c_str());
	if(!req.ed2k.SetFromHex(parts[2])) return false;
	
	return true;
}

/*void Link::AddSource(const address4& addr)
{
	sources.push_back(addr);
}

std::vector <address4> Link::GetSources() const
{
	return sources;
}*/

bool FromMagnet(const std::string& str, DownloadRequest& req)
{
	std::string lnk = str.substr(8);
	std::multimap <std::string, std::string> params;
	ExtractParams(lnk, params, '&');
	if(params.find("xt") == params.end()) //Case sensitive
		return false;
	std::cout << "MAGNET: " << str << std::endl;
	std::multimap <std::string, std::string>::iterator mmit;
	for(mmit = params.begin(); mmit != params.end(); mmit++) {
		std::cout << mmit->second << std::endl;
		std::string par = ToLower(mmit->first);
		if(par == "dn") req.base_name = mmit->second;
		else if(par == "xt") {
			std::string hash = mmit->second.substr(mmit->second.find_last_of(":") + 1);
			switch(GetHashType(mmit->second)) {
				case ED2K: req.ed2k.SetFromHex(hash); break;
				case SHA1: req.sha1.SetFromBase32(hash); break;
				case TTR: req.ttr.SetFromBase32(hash); break;
				case MD5: req.md5.SetFromHex(hash); break;
				case BP: 
				{
					req.bp.SetFromBase32(hash); 
					req.sha1 = req.bp.GetSHA1();
					req.ttr = req.bp.GetTTR();
					break;
				}
				case UNKNOWN: break;
			}
		}
		else if(par == "xl") 
			req.size = atoll(mmit->second.c_str());
		else if(par == "xs" && LeftMatch(mmit->second, "http://")) {
			std::string url = mmit->second.substr(7);
			std::cout << "URL: " << url << std::endl;
			std::string::size_type sep = url.find("/");
			if(sep != std::string::npos) {
				address4 addr(url.substr(0, sep));
				if(!addr.empty() && LeftMatch(url.substr(sep), "/uri-res/N2R?")) 
					req.sources[addr] = url.substr(sep);
				std::cout << "URL2: " << url.substr(sep) << std::endl;
			}
		}
	}
	
	return true;
	
}

HashType GetHashType(const std::string& str)
{
	std::string link = ToLower(str);
	if(str.find("urn:ed2k:") == 0) return ED2K;
	else if (str.find("urn:ed2khash:") == 0) return ED2K;
	else if (str.find("urn:bitprint:") == 0) return BP;
	else if (str.find("urn:bp:") == 0) return BP;
	else if (str.find("urn:sha1:") == 0) return SHA1;
	else if (str.find("urn:md5:") == 0) return MD5;
	else if (str.find("urn:tth:") == 0) return TTR;
	else if (str.find("urn:ttr:") == 0) return TTR;
	else return UNKNOWN;
}

/*void Link::AddHash(const HashSHA1& hash)
{
	if(!hash.IsEmpty()) sha1 = hash;
}

void Link::AddHash(const HashTTR& hash)
{
	if(!hash.IsEmpty()) ttr = hash;
}

void Link::AddHash(const HashMD5& hash)
{
	if(!hash.IsEmpty()) md5 = hash;
}

void Link::AddHash(const HashED2K& hash)
{
	if(!hash.IsEmpty()) ed2k = hash;
}

void Link::AddHash(const HashBP& hash)
{
	if(!hash.IsEmpty()) {
		sha1 = hash.GetSHA1(); //FIXME what if we already have ttr or sha1 differ from bp's?
		ttr = hash.GetTTR();
	}
}
	
void Link::SetName(const std::string& str)
{
	name = str;
}

std::string Link::Name() const
{
	return name;
}

int64 Link::Size() const
{
	return size;
}

void Link::SetSize(int64 sz)
{
	size = sz;
}

HashSHA1 Link::GetSHA1() const
{
	return sha1;
}
	
HashTTR Link::GetTTR() const
{
	return ttr;
}

HashMD5 Link::GetMD5() const
{
	return md5;
}

HashBP Link::GetBP() const
{
	if(!sha1.IsEmpty() && !ttr.IsEmpty()) 
		return HashBP(sha1, ttr);
	return HashBP();
}

HashED2K Link::GetED2K() const
{
	return ed2k;
}
*/
