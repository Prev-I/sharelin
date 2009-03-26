CC=g++
CFLAGS=-g -c -I /usr/local/include -I /usr/local/include/boost-1_34 -DDEBUG
LDFLAGS=-lpthread -lz
DEPEND=makedepend -Y

CPPSOURCES=netmanager.cpp main.cpp misc.cpp g2node.cpp g2packet.cpp sharedcache.cpp searchmanager.cpp \
verbose.cpp lib.cpp transceiver.cpp settings.cpp statistics.cpp webuihtml.cpp \
thread.cpp hubcache.cpp libitem.cpp uploader.cpp gatekeeper.cpp period.cpp trafmeter.cpp \
queryhashtable.cpp buffer.cpp types.cpp packets.cpp hash.cpp asyncsocket.cpp upfile.cpp \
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
netmanager.o: transceiver.h lib.h libitem.h hash.h packets.h g2packet.h
netmanager.o: queryhashtable.h sharedcache.h hubcache.h searchmanager.h
netmanager.o: gatekeeper.h
main.o: settings.h types.h statistics.h thread.h verbose.h lib.h libitem.h
main.o: hash.h packets.h g2packet.h misc.h queryhashtable.h sharedcache.h
main.o: netmanager.h period.h hubcache.h downloadmanager.h download.h
main.o: downloader.h asyncsocket.h trafmeter.h buffer.h partialfile.h
main.o: asyncfile.h filemap.h tigertree.h searchmanager.h gatekeeper.h
main.o: trafmanager.h uploadmanager.h uploader.h upfile.h webui.h remoteui.h
main.o: telnet.h
misc.o: misc.h verbose.h thread.h settings.h types.h base32.h
g2node.o: asyncsocket.h types.h trafmeter.h thread.h misc.h verbose.h
g2node.o: settings.h g2packet.h packets.h hash.h g2node.h buffer.h hubcache.h
g2node.o: period.h lib.h libitem.h queryhashtable.h sharedcache.h
g2node.o: netmanager.h searchmanager.h
g2packet.o: misc.h verbose.h thread.h settings.h types.h g2packet.h
sharedcache.o: sharedcache.h hash.h types.h thread.h queryhashtable.h misc.h
sharedcache.o: verbose.h settings.h
searchmanager.o: searchmanager.h thread.h types.h hash.h g2packet.h misc.h
searchmanager.o: verbose.h settings.h packets.h hubcache.h period.h
searchmanager.o: netmanager.h g2node.h buffer.h asyncsocket.h trafmeter.h
verbose.o: verbose.h thread.h
lib.o: misc.h verbose.h thread.h settings.h types.h g2node.h buffer.h
lib.o: asyncsocket.h trafmeter.h lib.h libitem.h hash.h packets.h g2packet.h
lib.o: queryhashtable.h sharedcache.h netmanager.h period.h
transceiver.o: buffer.h types.h g2packet.h misc.h verbose.h thread.h
transceiver.o: settings.h netmanager.h period.h transceiver.h trafmeter.h
settings.o: misc.h verbose.h thread.h settings.h types.h
statistics.o: misc.h verbose.h thread.h settings.h types.h statistics.h
webuihtml.o: webuihtml.h types.h settings.h misc.h verbose.h thread.h
webuihtml.o: netmanager.h period.h html.h download.h hash.h downloader.h
webuihtml.o: asyncsocket.h trafmeter.h buffer.h partialfile.h asyncfile.h
webuihtml.o: filemap.h tigertree.h searchmanager.h g2packet.h packets.h
webuihtml.o: downloadmanager.h uploadmanager.h uploader.h upfile.h lib.h
webuihtml.o: libitem.h queryhashtable.h sharedcache.h trafmanager.h
thread.o: thread.h
hubcache.o: misc.h verbose.h thread.h settings.h types.h hubcache.h
hubcache.o: g2packet.h packets.h hash.h period.h g2node.h buffer.h
hubcache.o: asyncsocket.h trafmeter.h netmanager.h
libitem.o: base32.h libitem.h hash.h types.h packets.h g2packet.h misc.h
libitem.o: verbose.h thread.h settings.h
uploader.o: misc.h verbose.h thread.h settings.h types.h libitem.h hash.h
uploader.o: packets.h g2packet.h uploader.h upfile.h asyncsocket.h
uploader.o: trafmeter.h lib.h queryhashtable.h sharedcache.h statistics.h
uploader.o: trafmanager.h
gatekeeper.o: misc.h verbose.h thread.h settings.h types.h asyncsocket.h
gatekeeper.o: trafmeter.h gatekeeper.h downloadmanager.h hash.h download.h
gatekeeper.o: period.h downloader.h buffer.h partialfile.h asyncfile.h
gatekeeper.o: filemap.h tigertree.h searchmanager.h g2packet.h packets.h
gatekeeper.o: uploadmanager.h uploader.h upfile.h lib.h libitem.h
gatekeeper.o: queryhashtable.h sharedcache.h
period.o: period.h
trafmeter.o: trafmeter.h
queryhashtable.o: misc.h verbose.h thread.h settings.h types.h
queryhashtable.o: queryhashtable.h
buffer.o: buffer.h types.h misc.h verbose.h thread.h settings.h
types.o: g2node.h buffer.h types.h asyncsocket.h trafmeter.h thread.h
packets.o: g2packet.h types.h misc.h verbose.h thread.h settings.h packets.h
packets.o: hash.h
hash.o: md5.h sha1.h ttr.h tiger.h hash.h types.h ed2khash.h
asyncsocket.o: period.h misc.h verbose.h thread.h settings.h types.h
asyncsocket.o: asyncsocket.h trafmeter.h
upfile.o: upfile.h types.h misc.h verbose.h thread.h settings.h
download.o: settings.h types.h downloader.h asyncsocket.h trafmeter.h
download.o: thread.h buffer.h hash.h partialfile.h asyncfile.h filemap.h
download.o: tigertree.h misc.h verbose.h download.h period.h searchmanager.h
download.o: g2packet.h packets.h trafmanager.h downloadmanager.h ttr.h
download.o: tiger.h
downloader.o: download.h types.h thread.h period.h hash.h downloader.h
downloader.o: asyncsocket.h trafmeter.h buffer.h partialfile.h asyncfile.h
downloader.o: filemap.h tigertree.h searchmanager.h g2packet.h misc.h
downloader.o: verbose.h settings.h packets.h trafmanager.h
tigertree.o: tigertree.h tiger.h ttr.h hash.h types.h misc.h verbose.h
tigertree.o: thread.h settings.h
webui.o: asyncsocket.h types.h trafmeter.h thread.h settings.h verbose.h
webui.o: webui.h remoteui.h searchmanager.h hash.h g2packet.h misc.h
webui.o: packets.h downloadmanager.h download.h period.h downloader.h
webui.o: buffer.h partialfile.h asyncfile.h filemap.h tigertree.h
webui.o: uploadmanager.h uploader.h upfile.h lib.h libitem.h queryhashtable.h
webui.o: sharedcache.h trafmanager.h netmanager.h html.h link.h webuihtml.h
asyncfile.o: asyncfile.h thread.h types.h
trafmanager.o: trafmanager.h thread.h settings.h types.h asyncsocket.h
trafmanager.o: trafmeter.h
downloadmanager.o: downloadmanager.h thread.h types.h hash.h download.h
downloadmanager.o: period.h downloader.h asyncsocket.h trafmeter.h buffer.h
downloadmanager.o: partialfile.h asyncfile.h filemap.h tigertree.h
downloadmanager.o: searchmanager.h g2packet.h misc.h verbose.h settings.h
downloadmanager.o: packets.h gatekeeper.h netmanager.h link.h
partialfile.o: verbose.h thread.h settings.h types.h tigertree.h ttr.h
partialfile.o: tiger.h filemap.h partialfile.h asyncfile.h misc.h download.h
partialfile.o: period.h hash.h downloader.h asyncsocket.h trafmeter.h
partialfile.o: buffer.h searchmanager.h g2packet.h packets.h
filemap.o: filemap.h thread.h types.h verbose.h misc.h settings.h
uploadmanager.o: uploadmanager.h thread.h period.h uploader.h upfile.h
uploadmanager.o: types.h asyncsocket.h trafmeter.h lib.h libitem.h hash.h
uploadmanager.o: packets.h g2packet.h misc.h verbose.h settings.h
uploadmanager.o: queryhashtable.h sharedcache.h trafmanager.h
remoteui.o: link.h hash.h types.h remoteui.h searchmanager.h thread.h
remoteui.o: g2packet.h misc.h verbose.h settings.h packets.h
remoteui.o: downloadmanager.h download.h period.h downloader.h asyncsocket.h
remoteui.o: trafmeter.h buffer.h partialfile.h asyncfile.h filemap.h
remoteui.o: tigertree.h uploadmanager.h uploader.h upfile.h lib.h libitem.h
remoteui.o: queryhashtable.h sharedcache.h trafmanager.h netmanager.h
telnet.o: telnet.h remoteui.h searchmanager.h thread.h types.h hash.h
telnet.o: g2packet.h misc.h verbose.h settings.h packets.h downloadmanager.h
telnet.o: download.h period.h downloader.h asyncsocket.h trafmeter.h buffer.h
telnet.o: partialfile.h asyncfile.h filemap.h tigertree.h uploadmanager.h
telnet.o: uploader.h upfile.h lib.h libitem.h queryhashtable.h sharedcache.h
telnet.o: trafmanager.h netmanager.h statistics.h
link.o: misc.h verbose.h thread.h settings.h types.h link.h hash.h
base32.o: base32.h
tiger.o: tiger.h
ttr.o: ttr.h tiger.h
sha1.o: sha1.h
md5.o: md5.h
ed2khash.o: ed2khash.h
