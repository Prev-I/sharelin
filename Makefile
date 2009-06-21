#Run "gmake" to build Sharelin
#You may want to rename sharelin.conf_sample to sharelin.conf and tweak it manually.

ifdef VERSION
	DISTNAME := sharelin-$(VERSION)
else
	DISTNAME := sharelin-r${shell svnversion .}
endif

CC=g++
CPPFLAGS=-g -c -I /usr/local/include -I /usr/local/include/boost-1_34 -DDEBUG -DTIXML_USE_STL -Wall
CFLAGS=-g -c
LDFLAGS=-lpthread -lz
DEPEND=makedepend -Y

VPATH = src

CPPSOURCES=netmanager.cpp main.cpp misc.cpp g2node.cpp g2packet.cpp sharedcache.cpp searchmanager.cpp \
verbose.cpp sharemanager.cpp transceiver.cpp settings.cpp statistics.cpp webuihtml.cpp tinystr.cpp tinyxml.cpp \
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
	$(CC) $(CPPFLAGS) $< -o $@
.c.o:
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(CPPOBJECTS) $(COBJECTS) $(EXECUTABLE)
rebuild:
	make clean
	make all

depend: $(CPPSOURCES) $(CSOURCES)
	$(DEPEND) $(CPPSOURCES) $(CSOURCES)

source-gz: 
	-$(RM) $(DISTNAME)-src.tar.gz
	svn export . $(DISTNAME)
	tar -czf $(DISTNAME)-src.tar.gz $(DISTNAME)
	svn delete --force $(DISTNAME)
	
# DO NOT DELETE

netmanager.o: netmanager.h thread.h types.h period.h g2node.h buffer.h
netmanager.o: asyncsocket.h trafmeter.h misc.h transceiver.h sharemanager.h
netmanager.o: queryhashtable.h searchmanager.h hash.h g2packet.h
netmanager.o: sharedcache.h hubcache.h settings.h verbose.h gatekeeper.h
main.o: settings.h types.h statistics.h thread.h verbose.h sharemanager.h
main.o: queryhashtable.h searchmanager.h hash.h g2packet.h misc.h buffer.h
main.o: sharedcache.h netmanager.h period.h hubcache.h downloadmanager.h
main.o: download.h downloader.h asyncsocket.h trafmeter.h partialfile.h
main.o: asyncfile.h filemap.h tigertree.h gatekeeper.h trafmanager.h
main.o: uploadmanager.h uploader.h webui.h remoteui.h telnet.h
misc.o: misc.h types.h base32.h settings.h g2packet.h buffer.h hash.h
misc.o: verbose.h thread.h
g2node.o: asyncsocket.h trafmeter.h thread.h types.h misc.h g2packet.h
g2node.o: buffer.h verbose.h g2node.h hubcache.h period.h netmanager.h
g2node.o: searchmanager.h hash.h
g2packet.o: misc.h types.h g2packet.h buffer.h
sharedcache.o: sharedcache.h hash.h types.h thread.h queryhashtable.h misc.h
sharedcache.o: tinyxml.h tinystr.h verbose.h
searchmanager.o: searchmanager.h thread.h types.h hash.h g2packet.h misc.h
searchmanager.o: buffer.h hubcache.h period.h settings.h netmanager.h
searchmanager.o: g2node.h asyncsocket.h trafmeter.h verbose.h
verbose.o: verbose.h thread.h
sharemanager.o: misc.h types.h g2node.h buffer.h asyncsocket.h trafmeter.h
sharemanager.o: thread.h sharemanager.h queryhashtable.h searchmanager.h
sharemanager.o: hash.h g2packet.h sharedcache.h netmanager.h period.h
sharemanager.o: verbose.h base32.h settings.h
transceiver.o: buffer.h types.h g2packet.h misc.h netmanager.h thread.h
transceiver.o: period.h transceiver.h trafmeter.h settings.h verbose.h
settings.o: misc.h types.h settings.h verbose.h thread.h
statistics.o: misc.h types.h verbose.h thread.h settings.h statistics.h
webuihtml.o: webuihtml.h types.h remoteui.h searchmanager.h thread.h hash.h
webuihtml.o: g2packet.h misc.h buffer.h downloadmanager.h download.h period.h
webuihtml.o: downloader.h asyncsocket.h trafmeter.h partialfile.h asyncfile.h
webuihtml.o: filemap.h tigertree.h uploadmanager.h uploader.h sharedcache.h
webuihtml.o: trafmanager.h netmanager.h settings.h verbose.h webtemplate.h
webuihtml.o: link.h sharemanager.h queryhashtable.h
tinystr.o: tinystr.h
tinyxml.o: tinyxml.h tinystr.h
thread.o: thread.h verbose.h
hubcache.o: misc.h types.h hubcache.h thread.h g2packet.h buffer.h period.h
hubcache.o: g2node.h asyncsocket.h trafmeter.h settings.h netmanager.h
hubcache.o: verbose.h
uploader.o: misc.h types.h uploader.h thread.h asyncsocket.h trafmeter.h
uploader.o: asyncfile.h sharedcache.h hash.h statistics.h trafmanager.h
uploader.o: sharemanager.h queryhashtable.h searchmanager.h g2packet.h
uploader.o: buffer.h verbose.h settings.h
gatekeeper.o: misc.h types.h asyncsocket.h trafmeter.h thread.h gatekeeper.h
gatekeeper.o: settings.h downloadmanager.h hash.h download.h period.h
gatekeeper.o: downloader.h buffer.h partialfile.h asyncfile.h filemap.h
gatekeeper.o: tigertree.h searchmanager.h g2packet.h uploadmanager.h
gatekeeper.o: uploader.h sharedcache.h verbose.h
trafmeter.o: trafmeter.h
tinyxmlerror.o: tinyxml.h tinystr.h
tinyxmlparser.o: tinyxml.h tinystr.h
queryhashtable.o: misc.h types.h queryhashtable.h
buffer.o: buffer.h types.h misc.h
types.o: g2node.h buffer.h types.h asyncsocket.h trafmeter.h thread.h
hash.o: md5.h sha1.h ttr.h tiger.h hash.h types.h ed2khash.h
asyncsocket.o: asyncsocket.h trafmeter.h thread.h types.h
webtemplate.o: webtemplate.h misc.h types.h
period.o: period.h
download.o: settings.h types.h downloader.h asyncsocket.h trafmeter.h
download.o: thread.h buffer.h hash.h partialfile.h asyncfile.h filemap.h
download.o: tigertree.h misc.h verbose.h download.h period.h searchmanager.h
download.o: g2packet.h trafmanager.h downloadmanager.h ttr.h tiger.h
downloader.o: download.h types.h thread.h period.h hash.h downloader.h
downloader.o: asyncsocket.h trafmeter.h buffer.h partialfile.h asyncfile.h
downloader.o: filemap.h tigertree.h searchmanager.h g2packet.h misc.h
downloader.o: verbose.h settings.h trafmanager.h
tigertree.o: tigertree.h tiger.h ttr.h hash.h types.h misc.h
webui.o: asyncsocket.h trafmeter.h thread.h types.h settings.h verbose.h
webui.o: webui.h remoteui.h searchmanager.h hash.h g2packet.h misc.h buffer.h
webui.o: downloadmanager.h download.h period.h downloader.h partialfile.h
webui.o: asyncfile.h filemap.h tigertree.h uploadmanager.h uploader.h
webui.o: sharedcache.h trafmanager.h netmanager.h webuihtml.h webtemplate.h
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
filemap.o: filemap.h thread.h types.h verbose.h misc.h
uploadmanager.o: uploadmanager.h thread.h period.h uploader.h asyncsocket.h
uploadmanager.o: trafmeter.h types.h asyncfile.h sharedcache.h hash.h
uploadmanager.o: settings.h verbose.h trafmanager.h misc.h
remoteui.o: link.h hash.h types.h remoteui.h searchmanager.h thread.h
remoteui.o: g2packet.h misc.h buffer.h downloadmanager.h download.h period.h
remoteui.o: downloader.h asyncsocket.h trafmeter.h partialfile.h asyncfile.h
remoteui.o: filemap.h tigertree.h uploadmanager.h uploader.h sharedcache.h
remoteui.o: trafmanager.h netmanager.h settings.h verbose.h
telnet.o: telnet.h remoteui.h searchmanager.h thread.h types.h hash.h
telnet.o: g2packet.h misc.h buffer.h downloadmanager.h download.h period.h
telnet.o: downloader.h asyncsocket.h trafmeter.h partialfile.h asyncfile.h
telnet.o: filemap.h tigertree.h uploadmanager.h uploader.h sharedcache.h
telnet.o: trafmanager.h netmanager.h settings.h verbose.h statistics.h
link.o: misc.h types.h link.h hash.h download.h thread.h period.h
link.o: downloader.h asyncsocket.h trafmeter.h buffer.h partialfile.h
link.o: asyncfile.h filemap.h tigertree.h searchmanager.h g2packet.h
base32.o: base32.h
tiger.o: tiger.h
ttr.o: ttr.h tiger.h
sha1.o: sha1.h
md5.o: md5.h
ed2khash.o: ed2khash.h
