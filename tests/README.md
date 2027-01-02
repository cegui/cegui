Automated testing
=================

CEGUI employs various automated testing executables to prevent breakages.

How to run all tests
--------------------

We use ctest which is part of cmake to run tests. You first need to enable
the tests that you want to run. Enable `CEGUI_BUILD_TESTS` and/or
`CEGUI_BUILD_DATAFILES_TEST` options in cmake.

Then run the tests using the following commands, based on your operating system:

* Linux / Mac OS X
```bash
cd $cegui_folder
cd build/
CEGUI_SAMPLE_DATAPATH=`pwd`/../datafiles/ ctest -V
```

* Windows
```
cd <cegui folder>
cd build/
set CEGUI_SAMPLE_DATAPATH=%CD%/../datafiles/
ctest -V -C <configuration>
```
Where `<configuration>` is one of: `Debug`, `Release` or `RelWithDebInfo`, depending on what configuration you have built.

Renderers
---------

`CEGUI_BUILD_OPENGL3_TESTS` builds tests that draw with the OpenGL 3 renderer. They need EGL and
libepoxy but no display, and they are skipped if there is no OpenGL driver.

`CEGUI_BUILD_VULKAN_TESTS` builds the same tests for the Vulkan renderer. They also check the calls with the
validation layer of Vulkan if it is installed.

* `CEGUI_TEST_EGL_DEVICE` is the index of the graphics card to use for OpenGL.
* `CEGUI_TEST_VULKAN_DEVICE` is the index of the graphics card to use for Vulkan.
* `CEGUI_TEST_PICTURES` is a folder for the drawn pictures, for example to compare two versions of CEGUI.
