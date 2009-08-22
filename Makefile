#Use gnu make to build sharelin (can be "gmake" on some os)
#You may want to rename sharelin.conf_sample to sharelin.conf and tweak it manually.

ifdef VERSION
	DISTNAME := sharelin-$(VERSION)
else
	DISTNAME := sharelin-r${shell svnversion .}
endif

CC=c++
CPPFLAGS=-g -c -I /usr/local/include -I /usr/local/include/boost-1_34 -Wall -DTIXML_USE_STL
CFLAGS=-g -c

ifdef DEBUG
	CPPFLAGS += -Werror -DDEBUG
	CFLAGS += -DDEBUG
endif

LDFLAGS=-lpthread -lz

VPATH = src

CPPSOURCES=netmanager.cpp main.cpp misc.cpp g2node.cpp g2packet.cpp sharedcache.cpp searchmanager.cpp url.cpp \
verbose.cpp sharemanager.cpp transceiver.cpp settings.cpp statistics.cpp webuihtml.cpp tinystr.cpp tinyxml.cpp \
thread.cpp hubcache.cpp uploader.cpp gatekeeper.cpp trafmeter.cpp tinyxmlerror.cpp tinyxmlparser.cpp uicommons.cpp \
queryhashtable.cpp buffer.cpp types.cpp asyncsocket.cpp webtemplate.cpp period.cpp dlthread.cpp discovery.cpp \
download.cpp downloader.cpp tigertree.cpp webui.cpp asyncfile.cpp trafmanager.cpp downloadmanager.cpp hashes.cpp \
filemap.cpp uploadmanager.cpp remoteui.cpp telnet.cpp link.cpp CyoEncode.cpp CyoDecode.cpp dnsresolver.cpp \
dlsources.cpp httptransfer.cpp updateswatch.cpp

CSOURCES=tiger.c sboxes.c ttr.c sha1.c md5.c ed2khash.c

CPPOBJECTS=$(CPPSOURCES:.cpp=.o)
COBJECTS=$(CSOURCES:.c=.o)
OBJECTS = $(CPPOBJECTS) $(COBJECTS)
OBJDIR = obj
EXECUTABLE=sharelin

OBJLIST = $(addprefix $(OBJDIR)/,$(OBJECTS))
DEPS = $(OBJLIST:.o=.d)

all: $(OBJDIR) $(EXECUTABLE)

$(OBJDIR):
	mkdir $(OBJDIR)
		
$(OBJDIR)/%.o: %.cpp
	$(CC) -MMD $(CPPFLAGS) -c $< -o $@

$(OBJDIR)/%.o: %.c
	$(CC) -MMD $(CFLAGS) -c $< -o $@

$(EXECUTABLE): $(OBJLIST)
	$(CC) $(LDFLAGS) $(OBJLIST) -o $@
	
.cpp.o:
	$(CC) $(CPPFLAGS) $< -o $@
.c.o:
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(OBJLIST) $(DEPS) $(EXECUTABLE)

rebuild:
	gmake clean
	gmake all

source-gz: 
	-$(RM) $(DISTNAME)-src.tar.gz
	svn export . $(DISTNAME)
	tar -czf $(DISTNAME)-src.tar.gz $(DISTNAME)
	svn delete --force $(DISTNAME)
	
-include $(DEPS)
