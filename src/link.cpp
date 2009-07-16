#include "misc.h"
#include <map>
#include "link.h"
#include <iostream>
#include "sharemanager.h"

enum HashType {UNKNOWN = 0, ED2K, SHA1, BP, TTR, MD5};

HashType GetHashType(const std::string& str);

bool TranslateLink(std::string link, DownloadRequest& req)
{
	link = DecodeURL(link);
	if(LeftMatchNoCase(link, "ed2k://")) return FromEd2k(link, req);
	else if(LeftMatchNoCase(link, "magnet:?")) return FromMagnet(link, req);
	
	return false;
}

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
	if(!req.ed2k.Decode(parts[2])) return false;
	
	return true;
}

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
				case ED2K: req.ed2k.Decode(hash); break;
				case SHA1: req.sha1.Decode(hash); break;
				case TTR: req.ttr.Decode(hash); break;
				case MD5: req.md5.Decode(hash); break;
				case BP: 
				{
					req.bp.Decode(hash); 
					DecomposeBP(req.bp, req.sha1, req.ttr);
					break;
				}
				case UNKNOWN: break;
			}
		}
		else if(par == "xl") 
			req.size = atoll(mmit->second.c_str());
		else if(par == "xs" && LeftMatch(mmit->second, "http://")) 
		{
			req.sources.push_back(mmit->second.substr(7));
			/*std::string url = mmit->second.substr(7);
			std::cout << "URL: " << url << std::endl;
			std::string::size_type sep = url.find("/");
			if(sep != std::string::npos) 
			{
				address4 addr(url.substr(0, sep));
				if(!addr.Empty() && LeftMatch(url.substr(sep), "/uri-res/N2R?")) 
					req.sources[addr] = url.substr(sep);
			}
			*/
			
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

