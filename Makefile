#Use GNU make utility (make on linux, sometimes - gmake)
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

LDFLAGS=-L/usr/local/lib -L/usr/lib -lpthread -lz -lboost_system

VPATH = src

CPPSOURCES=main.cpp verbose.cpp g2net.cpp netclient.cpp settings.cpp misc.cpp types.cpp hubcache.cpp discovery.cpp url.cpp \
	   g2node.cpp g2packet.cpp period.cpp staticname.cpp buffer.cpp zlib.cpp transceiver.cpp trinternals.cpp time.cpp \
	   packetscontainer.cpp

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

rebuild: clean all

source-gz: 
	-$(RM) $(DISTNAME)-src.tar.gz
	svn export . $(DISTNAME)
	tar -czf $(DISTNAME)-src.tar.gz $(DISTNAME)
	svn delete --force $(DISTNAME)
	
-include $(DEPS)
