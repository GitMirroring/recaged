#
# ReCaged - a Free Software, Futuristic, Racing Game
#
# Copyright (C) 2012, 2015, 2023 Mats Wahlberg
#
# This file is part of ReCaged.
#
# ReCaged is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# ReCaged is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with ReCaged.  If not, see <http://www.gnu.org/licenses/>.
#

#make sure aclocal picks up m4 dir and optional flags
ACLOCAL_AMFLAGS = -I build/m4 ${ACLOCAL_FLAGS}

SUBDIRS                 = src

#license directory... TODO: here or dist_doc_DATA? (cp entire dir by install-data-local?)
EXTRA_DIST		= #LICENSES
#(still keep it defined for the includes below)
include $(top_srcdir)/build/aminclude.am
include $(top_srcdir)/conf/aminclude.am
include $(top_srcdir)/data/aminclude.am
include $(top_srcdir)/doc/aminclude.am

#documentation+licenses install
nobase_dist_doc_DATA	= AUTHORS.txt LICENSE.txt INSTALL.txt NEWS.txt \
			  README.txt ChangeLog.txt LICENSES/CC0.txt \
			  LICENSES/CC-BY-SA-4.0.txt LICENSES/GPL-3.txt

#TODO: when icon... (hmm... probably in data/makefile.am instead!)
#pixmapsdir = $(datadir)/pixmaps
#dist_pixmaps_DATA = #data/icon...


#create ChangeLog.txt from git log
dist-hook:
	( echo "Copyright (C) 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2023 Mats Wahlberg"; \
	echo "Copying and distribution of this file, with or without modification,"; \
	echo "are permitted in any medium without royalty provided the copyright"; \
	echo "notice and this notice are preserved. This file is offered as-is,"; \
	echo "without any warranty."; \
	echo ""; \
	cd "$(top_srcdir)" && $(GIT) log --date=short --abbrev-commit ) \
	> ${distdir}/ChangeLog.txt

