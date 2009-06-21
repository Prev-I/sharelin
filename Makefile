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
	make clean
	make all

depend: $(CPPSOURCES) $(CSOURCES)
	$(DEPEND) $(CPPSOURCES) $(CSOURCES)

source-gz: 
	-$(RM) $(DISTNAME)-src.tar.gz
	svn export . $(DISTNAME)
	tar -czf $(DISTNAME)-src.tar.gz $(DISTNAME)
	svn delete --force $(DISTNAME)
	
-include $(DEPS)