#ifndef WEBUIHTML_H
#define WEBUIHTML_H
#include <string>
#include "types.h"

std::string KeyCurrentSettings();
std::string KeyNeighbors();
std::string HtmlDownloads();
std::string HtmlDownloaders();
std::string TemplateKey(std::string key);
std::string HtmlDownloadInfo(ID id);
std::string HtmlUploads();
std::string HtmlSearches();
std::string HtmlSearchResults(ID id);

class Template {
	std::string tpl;
	std::map <std::string, std::string> values;

public:
	Template() {}
	Template(const std::string& s): tpl(s) {}
	
	void Set(const std::string& s);
	bool Load(const std::string& fname, int max_size = 100 * 1024);
	void SetValue(const std::string& key, const std::string& value);
	void SetValue(const std::string& key, int value);
	std::string Get(int deep = 0) const;
	void ClearValues();
	void Append(const std::string& key, const std::string& value);
	void Append(const std::string& key, const Template& tpl);
};

Template LoadTemplate(const std::string& str);
Template GetTemplate(const std::string& str);
void LoadTemplates();


#endif //WEBUIHTML_H
