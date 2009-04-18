#ifndef WEBUIHTML_H
#define WEBUIHTML_H
#include <string>
#include "types.h"

std::string HtmlHome();
std::string HtmlDownloads();
//std::string TemplateKey(std::string key);
std::string HtmlDownloadInfo(ID id);
std::string HtmlUploads();
std::string HtmlSearches();
std::string HtmlSearchResults(ID id);
std::string HtmlLog();
std::string HtmlSettings();
std::string GetTemplate(const std::string& name);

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
	
	std::vector<std::string> lines;
	typedef std::vector <std::string> Val;
	std::map <std::string, Val> values;
	bool LoadChain(const std::string& name, int deep = 0);
	static std::string root_dir;
	std::string OnLine(const std::string& str) const;
	mutable FancyColor color;
	mutable int array_index;
	bool Evaluate(std::string expr) const;
	std::string GetValue(const std::string& key) const;

public:
	Template() {}
	Template(const std::string& fname);
	
	static void SetRootDir(const std::string& dir);
	
	void Set(const std::string& data_);
	bool Load(const std::string& fname);
	void Add(const std::string& key, const std::string& value);
	void Add(const std::string& key, int value);
	void Add(const std::string& key, const Template& tpl);
	std::string Get() const;
	void ClearValues();
};

#endif //WEBUIHTML_H
