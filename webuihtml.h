#ifndef WEBUIHTML_H
#define WEBUIHTML_H
#include <string>
#include "types.h"
#include "remoteui.h"

bool HandleCommand(const ui::Command& request, std::string& out);

#endif //WEBUIHTML_H
