COMPILING

In order to compile XGui, at the moment, you have to tinker some files.
We are not providing the standard "./configure && make && make install" process at this time.

## Platform-Specific Documentation

For detailed macOS compilation instructions, see [COMPILING_MACOS.md](COMPILING_MACOS.md)

## Dependencies

### Linux/GTK
	1 - libgtk-4-dev (GTK 4.12 or newer, developed and tested with GTK 4.20)
	2 - swig (optional for Python bindings)
	3 - python3-dev (optional for Python bindings)
	4 - gtk4-broadwayd (optional, package libgtk-4-bin on Debian/Ubuntu, to run the unit tests on a headless display: make -f Makefile.gtk unit)

### macOS
	1 - Xcode Command Line Tools (includes clang)
	2 - swig (optional for Python bindings, via Homebrew)
	3 - python3 (optional for Python bindings, via Homebrew)

## Available Makefiles

We are providing different Makefiles:

	1 - Makefile.gnustep	 - for compiling for GNU Step
	2 - Makefile.gtk	 - for compiling for GTK 4
	3 - Makefile.osx	 - for compiling for macOS (latest versions supported)

you can start compiling using:

	make -f (your makefile name here)

or, since I think you'll just compile for one single platform,
create a symlink of your desider makefile, for example:

	ln -s Makefile.gtk Makefile

and then just issue: 

	make

If everything goes out smoothly, you can also try:

	make python

to create python bindings.

