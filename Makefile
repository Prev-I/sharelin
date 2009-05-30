CC=g++
CFLAGS=-g -c -I /usr/local/include -I /usr/local/include/boost-1_34 -DDEBUG -DTIXML_USE_STL -Wall -Werror
LDFLAGS=-lpthread -lz
DEPEND=makedepend -Y

CPPSOURCES=netmanager.cpp main.cpp misc.cpp g2node.cpp g2packet.cpp sharedcache.cpp searchmanager.cpp \
verbose.cpp lib.cpp transceiver.cpp settings.cpp statistics.cpp webuihtml.cpp tinystr.cpp tinyxml.cpp \
thread.cpp hubcache.cpp uploader.cpp gatekeeper.cpp trafmeter.cpp tinyxmlerror.cpp tinyxmlparser.cpp \
queryhashtable.cpp buffer.cpp types.cpp hash.cpp asyncsocket.cpp webtemplate.cpp period.cpp \
download.cpp downloader.cpp tigertree.cpp webui.cpp asyncfile.cpp trafmanager.cpp downloadmanager.cpp \
partialfile.cpp filemap.cpp uploadmanager.cpp remoteui.cpp telnet.cpp link.cpp

CSOURCES=base32.c tiger.c sboxes.c ttr.c sha1.c md5.c ed2khash.c

CPPOBJECTS=$(CPPSOURCES:.cpp=.o)
COBJECTS=$(CSOURCES:.c=.o)
EXECUTABLE=sharelin

all: $(CPPSOURCES) $(CSOURCES) $(EXECUTABLE)
        
$(EXECUTABLE): $(CPPOBJECTS) $(COBJECTS)
	$(CC) $(LDFLAGS) $(COBJECTS) $(CPPOBJECTS) -o $@
	
.cpp.o:
	$(CC) $(CFLAGS) $< -o $@
.c.o:
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(CPPOBJECTS) $(COBJECTS) $(EXECUTABLE)
rebuild:
	make clean
	make all

depend: $(CPPSOURCES) $(CSOURCES)
	$(DEPEND) $(CPPSOURCES) $(CSOURCES)

# DO NOT DELETE

netmanager.o: netmanager.h thread.h types.h period.h g2node.h buffer.h
netmanager.o: asyncsocket.h trafmeter.h misc.h verbose.h settings.h
netmanager.o: transceiver.h lib.h queryhashtable.h searchmanager.h hash.h
netmanager.o: g2packet.h sharedcache.h hubcache.h gatekeeper.h
main.o: settings.h types.h statistics.h thread.h verbose.h lib.h
main.o: queryhashtable.h searchmanager.h hash.h g2packet.h misc.h buffer.h
main.o: sharedcache.h netmanager.h period.h hubcache.h downloadmanager.h
main.o: download.h downloader.h asyncsocket.h trafmeter.h partialfile.h
main.o: asyncfile.h filemap.h tigertree.h gatekeeper.h trafmanager.h
main.o: uploadmanager.h uploader.h webui.h remoteui.h telnet.h
misc.o: misc.h verbose.h thread.h settings.h types.h base32.h g2packet.h
misc.o: buffer.h hash.h
g2node.o: asyncsocket.h trafmeter.h thread.h types.h misc.h verbose.h
g2node.o: settings.h g2packet.h buffer.h g2node.h hubcache.h period.h lib.h
g2node.o: queryhashtable.h searchmanager.h hash.h sharedcache.h netmanager.h
g2packet.o: misc.h verbose.h thread.h settings.h types.h g2packet.h buffer.h
sharedcache.o: sharedcache.h hash.h types.h thread.h queryhashtable.h misc.h
sharedcache.o: verbose.h settings.h tinyxml.h tinystr.h
searchmanager.o: searchmanager.h thread.h types.h hash.h g2packet.h misc.h
searchmanager.o: verbose.h settings.h buffer.h hubcache.h period.h
searchmanager.o: netmanager.h g2node.h asyncsocket.h trafmeter.h
verbose.o: verbose.h thread.h
lib.o: misc.h verbose.h thread.h settings.h types.h g2node.h buffer.h
lib.o: asyncsocket.h trafmeter.h lib.h queryhashtable.h searchmanager.h
lib.o: hash.h g2packet.h sharedcache.h netmanager.h period.h base32.h
transceiver.o: buffer.h types.h g2packet.h misc.h verbose.h thread.h
transceiver.o: settings.h netmanager.h period.h transceiver.h trafmeter.h
settings.o: misc.h verbose.h thread.h settings.h types.h
statistics.o: misc.h verbose.h thread.h settings.h types.h statistics.h
webuihtml.o: webuihtml.h types.h remoteui.h searchmanager.h thread.h hash.h
webuihtml.o: g2packet.h misc.h verbose.h settings.h buffer.h
webuihtml.o: downloadmanager.h download.h period.h downloader.h asyncsocket.h
webuihtml.o: trafmeter.h partialfile.h asyncfile.h filemap.h tigertree.h
webuihtml.o: uploadmanager.h uploader.h lib.h queryhashtable.h sharedcache.h
webuihtml.o: trafmanager.h netmanager.h webtemplate.h link.h
tinystr.o: tinystr.h
tinyxml.o: tinyxml.h tinystr.h
thread.o: thread.h verbose.h
hubcache.o: misc.h verbose.h thread.h settings.h types.h hubcache.h
hubcache.o: g2packet.h buffer.h period.h g2node.h asyncsocket.h trafmeter.h
hubcache.o: netmanager.h
uploader.o: misc.h verbose.h thread.h settings.h types.h uploader.h
uploader.o: asyncsocket.h trafmeter.h asyncfile.h lib.h queryhashtable.h
uploader.o: searchmanager.h hash.h g2packet.h buffer.h sharedcache.h
uploader.o: statistics.h trafmanager.h
gatekeeper.o: misc.h verbose.h thread.h settings.h types.h asyncsocket.h
gatekeeper.o: trafmeter.h gatekeeper.h downloadmanager.h hash.h download.h
gatekeeper.o: period.h downloader.h buffer.h partialfile.h asyncfile.h
gatekeeper.o: filemap.h tigertree.h searchmanager.h g2packet.h
gatekeeper.o: uploadmanager.h uploader.h lib.h queryhashtable.h sharedcache.h
trafmeter.o: trafmeter.h
tinyxmlerror.o: tinyxml.h tinystr.h
tinyxmlparser.o: tinyxml.h tinystr.h
queryhashtable.o: misc.h verbose.h thread.h settings.h types.h
queryhashtable.o: queryhashtable.h
buffer.o: buffer.h types.h misc.h verbose.h thread.h settings.h
types.o: g2node.h buffer.h types.h asyncsocket.h trafmeter.h thread.h
hash.o: md5.h sha1.h ttr.h tiger.h hash.h types.h ed2khash.h
asyncsocket.o: asyncsocket.h trafmeter.h thread.h types.h
webtemplate.o: webtemplate.h misc.h verbose.h thread.h settings.h types.h
period.o: period.h
download.o: settings.h types.h downloader.h asyncsocket.h trafmeter.h
download.o: thread.h buffer.h hash.h partialfile.h asyncfile.h filemap.h
download.o: tigertree.h misc.h verbose.h download.h period.h searchmanager.h
download.o: g2packet.h trafmanager.h downloadmanager.h ttr.h tiger.h
downloader.o: download.h types.h thread.h period.h hash.h downloader.h
downloader.o: asyncsocket.h trafmeter.h buffer.h partialfile.h asyncfile.h
downloader.o: filemap.h tigertree.h searchmanager.h g2packet.h misc.h
downloader.o: verbose.h settings.h trafmanager.h
tigertree.o: tigertree.h tiger.h ttr.h hash.h types.h misc.h verbose.h
tigertree.o: thread.h settings.h
webui.o: asyncsocket.h trafmeter.h thread.h types.h settings.h verbose.h
webui.o: webui.h remoteui.h searchmanager.h hash.h g2packet.h misc.h buffer.h
webui.o: downloadmanager.h download.h period.h downloader.h partialfile.h
webui.o: asyncfile.h filemap.h tigertree.h uploadmanager.h uploader.h lib.h
webui.o: queryhashtable.h sharedcache.h trafmanager.h netmanager.h
webui.o: webuihtml.h webtemplate.h
asyncfile.o: asyncfile.h thread.h types.h
trafmanager.o: trafmanager.h thread.h settings.h types.h asyncsocket.h
trafmanager.o: trafmeter.h
downloadmanager.o: downloadmanager.h thread.h types.h hash.h download.h
downloadmanager.o: period.h downloader.h asyncsocket.h trafmeter.h buffer.h
downloadmanager.o: partialfile.h asyncfile.h filemap.h tigertree.h
downloadmanager.o: searchmanager.h g2packet.h misc.h verbose.h settings.h
downloadmanager.o: gatekeeper.h netmanager.h link.h
partialfile.o: verbose.h thread.h settings.h types.h tigertree.h ttr.h
partialfile.o: tiger.h filemap.h partialfile.h asyncfile.h hash.h misc.h
partialfile.o: download.h period.h downloader.h asyncsocket.h trafmeter.h
partialfile.o: buffer.h searchmanager.h g2packet.h
filemap.o: filemap.h thread.h types.h verbose.h misc.h settings.h
uploadmanager.o: uploadmanager.h thread.h period.h uploader.h asyncsocket.h
uploadmanager.o: trafmeter.h types.h asyncfile.h lib.h queryhashtable.h
uploadmanager.o: searchmanager.h hash.h g2packet.h misc.h verbose.h
uploadmanager.o: settings.h buffer.h sharedcache.h trafmanager.h
remoteui.o: link.h hash.h types.h remoteui.h searchmanager.h thread.h
remoteui.o: g2packet.h misc.h verbose.h settings.h buffer.h downloadmanager.h
remoteui.o: download.h period.h downloader.h asyncsocket.h trafmeter.h
remoteui.o: partialfile.h asyncfile.h filemap.h tigertree.h uploadmanager.h
remoteui.o: uploader.h lib.h queryhashtable.h sharedcache.h trafmanager.h
remoteui.o: netmanager.h
telnet.o: telnet.h remoteui.h searchmanager.h thread.h types.h hash.h
telnet.o: g2packet.h misc.h verbose.h settings.h buffer.h downloadmanager.h
telnet.o: download.h period.h downloader.h asyncsocket.h trafmeter.h
telnet.o: partialfile.h asyncfile.h filemap.h tigertree.h uploadmanager.h
telnet.o: uploader.h lib.h queryhashtable.h sharedcache.h trafmanager.h
telnet.o: netmanager.h statistics.h
link.o: misc.h verbose.h thread.h settings.h types.h link.h hash.h download.h
link.o: period.h downloader.h asyncsocket.h trafmeter.h buffer.h
link.o: partialfile.h asyncfile.h filemap.h tigertree.h searchmanager.h
link.o: g2packet.h
base32.o: base32.h
tiger.o: tiger.h
ttr.o: ttr.h tiger.h
sha1.o: sha1.h
md5.o: md5.h
ed2khash.o: ed2khash.h
