#ifndef WEBUIHTML_H
#define WEBUIHTML_H
#include <string>
#include "types.h"

/*const std::string TPL_INDEX = 		"webui/index.tpl";
const std::string TPL_HOME = 			"webui/home.tpl";
const std::string TPL_DOWNLOADS = 		"webui/downloads.tpl";
const std::string TPL_DOWNLOADERS = 	"webui/downloaders.tpl";
const std::string TPL_HEADER = 		"webui/header.tpl";
const std::string TPL_FOOTER = 		"webui/footer.tpl";
const std::string TPL_SEARCH_FORM = 	"webui/searchform.tpl";
const std::string TPL_SETTINGS = 		"webui/settings.tpl";*/


std::string KeyCurrentSettings();
std::string KeyNeighbors();
std::string HtmlDownloads();
std::string HtmlDownloaders();
//std::string TemplateKey(std::string key);
std::string HtmlDownloadInfo(ID id);
std::string HtmlUploads();
std::string HtmlSearches();
std::string HtmlSearchResults(ID id);
std::string HtmlRecentlyDownloaded();
std::string HtmlVerboseHistory();


class Template {
	std::string tpl;
	std::map <std::string, std::string> values;

public:
	Template() {}
	Template(const std::string& fname);
	
	void Set(const std::string& s);
	bool Load(const std::string& fname);
	void SetValue(const std::string& key, const std::string& value);
	void SetValue(const std::string& key, int value);
	std::string Get(int deep = 0) const;
	void ClearValues();
	void Append(const std::string& key, const std::string& value);
	void Append(const std::string& key, const Template& tpl);
};

Template LoadTemplate(const std::string& str);
//Template GetTemplate(const std::string& str);
//void LoadTemplates();


#endif //WEBUIHTML_H
