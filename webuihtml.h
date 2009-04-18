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
//std::string KeyNeighbors();
std::string HtmlHome();
std::string HtmlDownloads();
std::string HtmlDownloaders();
//std::string TemplateKey(std::string key);
std::string HtmlDownloadInfo(ID id);
std::string HtmlUploads();
std::string HtmlSearches();
std::string HtmlSearchResults(ID id);
std::string HtmlRecentlyDownloaded();
std::string HtmlVerboseHistory();
std::string HtmlSettings();

class FancyColor {
	bool flag;
public:
	void Reset(bool dark = true) { flag = dark; }
	
	std::string Get()
	{
		flag = !flag;
		return flag ? "#FAFAFA" : "#DFDFDF";
	}
	
	FancyColor() { Reset(); }	
};


class Template {
	struct bad_expression {
		bad_expression(const std::string& expr, const std::string& m) {
			msg = m + "(" + expr + ")";
		}
		std::string msg;
	};
	struct out_of_range {};
	std::vector<std::string> lines;
	typedef std::vector <std::string> Val;
	std::map <std::string, Val> values;
	bool LoadChain(const std::string& name, int deep = 0);
	static std::string root_dir;
	std::string OnText(const std::string& str) const;
	std::string OnLine(const std::string& str) const;
	//mutable std::map <std::string, int> index_map;
//	enum Status {GOOD, END_OF_ARRAY, ARRAY_RANGE, UNDECLARED};
	//mutable Status status;
	mutable FancyColor color;
	mutable int array_index;
	mutable bool end_of_array;
	bool Evaluate(std::string expr) const;
//	std::string OnForeach(std::stringstream& s) const;
	bool GetValue(const std::string& key, std::string& val) const;
//	std::string ReadBlock(std::stringstream& s, const std::string& begin, const std::string& end) const;
//	std::string OnIf(std::stringstream& s, const std::string& str) const;

public:
	Template() {}
	Template(const std::string& fname);
	
	static void SetRootDir(const std::string& dir);
	
	void Set(const std::string& data_);
	bool Load(const std::string& fname);
	void Set(const std::string& key, const std::string& value);
	void Set(const std::string& key, int value);
	void Set(const std::string& key, const Template& tpl);
	std::string Get() const;
	void ClearValues();
	void Append(const std::string& key, const std::string& value);
	void Append(const std::string& key, const Template& tpl);
//	Template SubTpl(const std::string& name);
};
Template LoadTemplate(const std::string& str);
//Template GetTemplate(const std::string& str);
//void LoadTemplates();

#endif //WEBUIHTML_H
