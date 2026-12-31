/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2026 Florian Richter
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#include "CEGUI/DefaultResourceProvider.h"
#include "CEGUI/DataContainer.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/System.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(DefaultResourceProviderTests)

BOOST_AUTO_TEST_CASE(DirectoryIsNotAFile)
{
    ResourceProvider* const provider = System::getSingleton().getResourceProvider();
    RawDataContainer data;
    // The size that is reported for a directory depends on the file system
    BOOST_CHECK_THROW(provider->loadRawDataContainer("../schemes", data, "schemes"), FileIOException);
    BOOST_CHECK_THROW(provider->loadRawDataContainer("/tmp", data, ""), FileIOException);
    BOOST_CHECK_THROW(provider->loadRawDataContainer("Missing.scheme", data, "schemes"), FileIOException);
}

BOOST_AUTO_TEST_CASE(FileIsLoaded)
{
    ResourceProvider* const provider = System::getSingleton().getResourceProvider();
    RawDataContainer data;
    provider->loadRawDataContainer("TaharezLook.scheme", data, "schemes");
    BOOST_TEST(data.getSize() > 0u);
    provider->unloadRawDataContainer(data);
}

BOOST_AUTO_TEST_SUITE_END()
