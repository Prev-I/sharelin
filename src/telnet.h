#ifndef TELNET_H
#define TELNET_H

#include "remoteui.h"

class Telnet: public ui::Server {
	
protected:
	ui::Client* CreateClient();
	void OnClientConnected(ui::Client* p);

public:
	~Telnet() { Close(); }
};


#endif //TELNET_H
