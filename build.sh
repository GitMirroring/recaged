#!/bin/sh
#
# ReCaged - a Free Software, Futuristic, Racing Game
#
# Copyright (C) 2012, 2014, 2015, 2023, 2024 Mats Wahlberg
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
# along with ReCaged  If not, see <http://www.gnu.org/licenses/>.
#

#
# This is a hackish script for more obscure building processes. Right now it
# only exists for windows builds, to help installing dependencies and building
# an installer. It will print a usage summary when run.
#
# It will be replaced and extended for android (and more!) in the future.
#

#native or cross compiling?
case "$(uname -s)" in
	MINGW*|MSYS*) #mingw/msys
		echo '(detected native build, mingw/msys)'
		BUILDTYPE="W32NATIVE"
		;;
	*)
		echo "TODO!"
		echo '(detected cross-compilation build)'
		BUILDTYPE="W32CROSS"
		echo "WARNING: CROSS COMPILING NOT IMPLEMENTED YET!"
		;;
esac


#paths:
#this would be ideal:
#BASEDIR="$HOME/ReCaged"
#but msys can create home dirs with spaces (depending on user name)...
case $HOME in
	*\ *) #space
		echo "(detected space in \$HOME, using /opt/recaged_dev instead of ~/.recaged_dev)"
		BASEDIR="/opt/recaged_dev"
		;;
	*)
		BASEDIR="$HOME/.recaged_dev"
		;;
esac

#just to separate from text above
echo ""

#the actual dirs, based on the one above:
BUILDDIR="$BASEDIR/BUILD"
LIBDIR="$BASEDIR/LIBS"



#create directories, make sure build is empty
rm -rf "$BUILDDIR"
mkdir -p "$LIBDIR" "$BUILDDIR" || exit 1

#and extend custom execution paths
export PATH="$LIBDIR/bin:$PATH"
export CPPFLAGS="-I$LIBDIR/include"
export LDFLAGS="-L$LIBDIR/lib"

#decide number of parallel jobs (if nproc exists)
if (which nproc >/dev/null)
then
	#number of jobs=processors+1
	export JOBS="-j$(($(nproc)+1))"
else
	#mingw does not have nproc, use a (hopefully) safe default
	export JOBS="-j4"
fi

#check for what to do
case $1 in

w32inst)

	echo ""
	echo "Creating w32 installer..."
	echo ""

	#create autoconf script/files if missing
	if [ ! -e configure ]
	then
		echo "Creating autoconf script"
		autoreconf -fvi || exit 1
	fi

	#try building
	echo "Running configure and make"
	if ! ( ./configure --enable-w32static --enable-w32console --disable-manpage --prefix="$BUILDDIR"  && make clean && make $JOBS && make install)
	then
		echo ""
		echo "ERROR!"
		echo ""
		exit 1
	fi

	echo ""
	echo "Final tweaks..."
	echo ""

	#install dist files and remove debug symbols in tmp
	make install-strip || exit 1

	#pack
	echo ""
	echo "Building installer..."
	echo ""

	#convert most text files (add CRLF)
	#note: unix2dos got the "-n" option, but most mingw/msys installs got old versions:
	find "$BUILDDIR" -name "*.txt" -exec unix2dos "{}" \;

	#copy extra files for installer
	cp build/w32/header.bmp "$BUILDDIR"
	cp build/w32/installer.nsi "$BUILDDIR"
	cp build/w32/side.bmp "$BUILDDIR"
	cp build/w32/version.nsh "$BUILDDIR"

	#move and rename executable
	mv "$BUILDDIR"/games/recaged.exe "$BUILDDIR"/ReCaged.exe

	#find nsis the stupid way
	MAKENSIS="$PROGRAMFILES/NSIS/makensis"
	if [ -e "$MAKENSIS" ]
	then
		"$MAKENSIS" "$BUILDDIR"/installer.nsi

		for f in "$BUILDDIR"/ReCaged*Setup.exe; do
			if [ -e "$f" ]; then
				mv "$f" .

				echo ""
				echo "Installer should now have been created!"
				echo ""
				exit 0
			fi
		done

		echo ""
		echo "ERROR!"
		echo ""
		exit 1
	else
		echo ""
		echo "Please install NSIS (in the default path!)..."
		echo ""
		exit 1
	fi

	;;


w32deps)

	echo ""
	echo "Getting build dependencies..."
	echo ""

	if [ "$BUILDTYPE" = "W32NATIVE" ]; then
		if ! test -e /etc/fstab
		then
			echo ""
			echo "WARNING: no fstab, /mingw probably not set up! creating!"
			echo ""
			echo "$HOMEDRIVE/mingw /mingw" > /etc/fstab
		fi

		echo "Installing packages using mingw-get..."

		#using mingw pre-built packages:
		mingw-get install mingw32-libz-dll mingw32-gcc mingw32-gcc-g++ mingw32-make mingw32-autotools msys-vim msys-help2man

		echo "NOTE: WARNINGS ABOVE CAN BE IGNORED! MOST LIKELY THE PACKAGES ARE ALREADY INSTALLED!"

		#yes, I like vim...
		if ! test -e "$HOME/.vimrc"
		then
			echo "...vim text editor not configured. using example config"
			cp /usr/share/vim/vim*/vimrc_example.vim "$HOME/.vimrc"
		fi
	fi

	echo "Compiling and installing libraries..."
	#sdl
	if ! command -v sdl-config 1>/dev/null
	then
		echo ""
		echo "Getting SDL..."
		echo ""

		cd "$BUILDDIR" || exit 1
		curl -L -o sdl.tgz "https://github.com/libsdl-org/SDL-1.2/archive/refs/heads/main.tar.gz"
		tar xf sdl.tgz

		if ! (cd SDL-*&& \
			./configure --disable-stdio-redirect --prefix="$LIBDIR"&& \
			make $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#ode
	if ! command -v ode-config 1>/dev/null
	then
		echo ""
		echo "Getting ODE..."
		echo ""

		cd "$BUILDDIR" || exit 1
		curl -L -o ode.tgz 'https://bitbucket.org/odedevs/ode/get/HEAD.tar.gz'
		tar xf ode.tgz

		if ! (cd odedevs*&& \
			./bootstrap && \
			./configure --enable-libccd --disable-demos --prefix="$LIBDIR"&& \
			make $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#zlib
	if [ ! -e "$LIBDIR/include/zlib.h" ]
	then
		echo "Getting Zlib..."
		echo ""

		cd "$BUILDDIR" || exit 1
		curl -L -o z.tgz "https://github.com/madler/zlib/archive/refs/heads/master.tar.gz"
		tar xf z.tgz

		export BINARY_PATH="$LIBDIR/bin"
		export INCLUDE_PATH="$LIBDIR/include"
		export LIBRARY_PATH="$LIBDIR/lib"

		if ! (cd zlib-*&& \
			make -f win32/Makefile.gcc $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#png
	if [ ! -e "$LIBDIR/include/png.h" ]
	then
		echo "Getting LIBPNG..."
		echo ""

		echo "Figuring out latest version..."
		PNGV=$(curl -L 'http://www.libpng.org/pub/png/libpng.html' 2>/dev/null|grep -m 1 "http://prdownloads.*libpng-.*.tar.gz"|cut -d'"' -f2)
		echo "Latest version might be: \"$PNGV\" - trying..."

		cd "$BUILDDIR" || exit 1
		curl -L -o png.tgz "$PNGV"
		tar xf png.tgz > /dev/null 2>&1 #ignore gid_t warning

		if ! (cd libpng-*&& \
			./configure --prefix="$LIBDIR"&& \
			make $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#jpeg
	if [ ! -e "$LIBDIR/include/jpeglib.h" ]
	then
		echo ""
		echo "Getting LIBJPEG..."
		echo ""

		echo "Figuring out latest version..."
		JPEGV=$(curl -L 'http://www.ijg.org/' 2>/dev/null|grep "files/jpegsrc.*tar.gz\""|cut -d'"' -f2)
		echo "Latest version might be: \"$JPEGV\" - trying..."

		cd "$BUILDDIR" || exit 1
		curl -L -o jpeg.tgz "http://www.ijg.org/$JPEGV"
		tar xf jpeg.tgz > /dev/null 2>&1 #ignore gid_t warning

		if ! (cd jpeg-*&& \
			./configure --prefix="$LIBDIR"&& \
			make $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#glew
	if [ ! -e "$LIBDIR/include/GL/glew.h" ]
	then
		echo ""
		echo "Getting GLEW..."
		echo ""

		#NOTE: ACTUALLY NEEDS AN OLDER VERSION (problems building recent versions)
		cd "$BUILDDIR" || exit 1
		curl -L -o glew.tgz 'https://sourceforge.net/projects/glew/files/glew/1.13.0/glew-1.13.0.tgz/download'
		tar xf glew.tgz

		if ! (cd glew-*&& \
			GLEW_DEST="$LIBDIR" make $JOBS install)
		then
			echo ""
			echo "ERROR!"
			echo ""
			exit 1
		fi
	fi

	#nsis
	if [ "$BUILDTYPE" = "W32NATIVE" ]; then
		#nsis (always try this, best way to update I guess)
		cd "$HOME" || exit 1 #otherwise browser will prevent deletion of BUILDDIR
		echo ""
		echo "Almost done! Now just install NSIS..."
		echo ""
		echo "NOTE: Keep installation path and options/plug-ins at default!"
		cmd //c start "" 'http://sourceforge.net/projects/nsis/files/latest/download?source=files'
	fi

	;;


w32update)

	echo ""
	echo "Getting updates..."
	echo ""

	if [ "$BUILDTYPE" = "W32NATIVE" ]; then
		mingw-get update
		mingw-get upgrade
	fi

	echo ""
	echo "Deleting \"$LIBDIR\" to perform reinstallation"
	echo ""

	rm -rf "$LIBDIR"

	echo "Installing dependencies again"
	"$0" w32deps

	;;


w32quick)

	echo ""
	echo "Doing a quick configuration for manual builds"
	echo ""

	#create autoconf script/files if missing
	if [ ! -e configure ]
	then
		echo "Creating autoconf script"
		autoreconf -fvi || exit 1
	fi

	echo "./configure..."
	./configure --enable-w32static --enable-w32console --disable-manpage || exit 1

	echo ""
	echo "Okay! Now just type \"make\" to compile! You can also do \"make $JOBS\" to increase build speed."
	;;


osxquick)
	echo "TODO!"
	#create autoconf script/files if missing
	if [ ! -e configure ]
	then
		echo "Creating autoconf script"
		autoreconf -fvi || exit 1
	fi
	./configure CPPFLAGS=-I/opt/local/include LDFLAGS=-L/opt/local/lib || exit 1
	echo "TODO: package it up..."
	;;

debpkg)
	echo  "TODO!"
	#make distdir distdir=build/debian-build/...hmm...
	make dist-gzip || exit 1
	#cd build/build-debian || exit 1
	cd build/"$BUILDDIR" || exit 1
	#tar xf ../../recaged-*.tar.gz || exit 1
	ln -s ../../recaged-0.8.0~git.tar.gz recaged_0.8.0~git.orig.tar.gz || exit 1
	tar xf recaged_0.8.0~git.orig.tar.gz || exit 1
	#cd ./* || exit 1
	cd recaged_0.8.0~git || exit 1
	#ln -s ../../debian debian || exit 1
	cp -r ../../debian_notnative debian || exit 1
	debuild || exit 1
	;;

*)

	echo "Usage: \"$0 COMMAND\" where COMMAND is one of the following:"
	echo "	w32inst		- compile and create w32 installer"
	echo "	w32deps		- install everything needed for compiling+packing (+vim)"
	echo "	w32update	- update everything (will delete \"$LIBDIR\")"
	echo "	w32quick	- configure for manual+repeated builds (for developers)"
	echo "(see README for more details)"

	;;
esac


cd "$HOME" || exit 1
rm -rf "$BUILDDIR"

