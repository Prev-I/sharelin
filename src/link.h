#ifndef LINK_H
#define LINK_H

#include <string>

struct DownloadRequest;

bool TranslateLink(std::string link, DownloadRequest& req);
bool FromEd2k(const std::string& str, DownloadRequest& req);
bool FromMagnet(const std::string& str, DownloadRequest& req);

#endif //LINK_H
