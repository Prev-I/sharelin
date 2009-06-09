#ifndef TELNET_H
#define TELNET_H

#include "remoteui.h"

class Telnet: public UIServer {
	
protected:
	UIClient* CreateClient();
	void OnClientConnected(UIClient* p);

public:
	~Telnet() { Close(); }
};


#endif //TELNET_H
