/***************************************************************************
 *   Copyright (C) 2004 - 2027 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2027 Florian Richter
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
#include "CEGUI/SmallVector.h"
#include "CEGUI/UDim.h"

#include <boost/test/unit_test.hpp>

#include <string>
#include <utility>
#include <vector>

using namespace CEGUI;

namespace
{
struct TrackedValue
{
    static int liveCount;
    int value = 0;

    explicit TrackedValue(int v) : value(v) { ++liveCount; }
    TrackedValue(const TrackedValue& other) : value(other.value) { ++liveCount; }
    TrackedValue(TrackedValue&& other) noexcept : value(other.value) { ++liveCount; }
    ~TrackedValue() { --liveCount; }
};

int TrackedValue::liveCount = 0;
}

BOOST_AUTO_TEST_SUITE(SmallVectorTests)

BOOST_AUTO_TEST_CASE(InlineOperations)
{
    SmallVector<int, 4> values;
    BOOST_TEST(values.empty());
    BOOST_TEST(values.size() == 0u);
    BOOST_TEST(values.capacity() == 4u);

    values.push_back(10);
    values.emplace_back(20);
    values.push_back(30);
    BOOST_TEST(values.size() == 3u);
    BOOST_TEST(values.capacity() == 4u);
    BOOST_TEST(values[0] == 10);
    BOOST_TEST(values[1] == 20);
    BOOST_TEST(values.back() == 30);

    std::vector<int> reversed(values.rbegin(), values.rend());
    BOOST_TEST((reversed == std::vector<int>{30, 20, 10}));

    values.pop_back();
    BOOST_TEST(values.size() == 2u);
    BOOST_TEST(values.back() == 20);

    values.clear();
    BOOST_TEST(values.empty());
}

BOOST_AUTO_TEST_CASE(SpillAndMultipleGrowths)
{
    SmallVector<int, 4> values;
    for (int i = 0; i < 40; ++i)
        values.push_back(i * 3);

    BOOST_TEST(values.size() == 40u);
    BOOST_TEST(values.capacity() >= 40u);
    for (int i = 0; i < 40; ++i)
        BOOST_TEST(values[static_cast<size_t>(i)] == i * 3);
}

BOOST_AUTO_TEST_CASE(ReserveEmptyThenGrowPastReserved)
{
    SmallVector<int, 4> values;
    values.reserve(8);
    BOOST_TEST(values.empty());
    BOOST_TEST(values.capacity() == 8u);

    for (int i = 0; i < 20; ++i)
        values.push_back(i + 1);

    BOOST_TEST(values.size() == 20u);
    for (int i = 0; i < 20; ++i)
        BOOST_TEST(values[static_cast<size_t>(i)] == i + 1);
}

BOOST_AUTO_TEST_CASE(PushBackSelfReferenceAcrossReallocation)
{
    SmallVector<int, 2> values;
    values.push_back(42);
    values.push_back(99);
    values.push_back(values[0]);

    BOOST_TEST(values.size() == 3u);
    BOOST_TEST(values[0] == 42);
    BOOST_TEST(values[1] == 99);
    BOOST_TEST(values[2] == 42);
}

BOOST_AUTO_TEST_CASE(FillAndVectorSnapshotConstructors)
{
    SmallVector<UDim, 4> inlineDims(3, UDim(0.5f, 10.0f));
    BOOST_TEST(inlineDims.size() == 3u);
    BOOST_TEST(inlineDims.capacity() == 4u);
    for (const UDim& dim : inlineDims)
        BOOST_TEST(dim == UDim(0.5f, 10.0f));

    SmallVector<UDim, 4> spilledDims(10, UDim(0.25f, 5.0f));
    BOOST_TEST(spilledDims.size() == 10u);
    BOOST_TEST(spilledDims.capacity() == 10u);
    for (const UDim& dim : spilledDims)
        BOOST_TEST(dim == UDim(0.25f, 5.0f));

    const std::vector<int> emptySrc;
    SmallVector emptyCopy(emptySrc);
    BOOST_TEST(emptyCopy.empty());

    std::vector<int> largeSrc;
    for (int i = 0; i < 25; ++i)
        largeSrc.push_back(i);
    SmallVector largeCopy(largeSrc);
    BOOST_TEST(largeCopy.size() == 25u);
    for (int i = 0; i < 25; ++i)
        BOOST_TEST(largeCopy[static_cast<size_t>(i)] == i);
}

BOOST_AUTO_TEST_CASE(NonTrivialTypeLifetime)
{
    TrackedValue::liveCount = 0;
    {
        SmallVector<TrackedValue, 2> values;
        values.emplace_back(1);
        values.emplace_back(2);
        BOOST_TEST(TrackedValue::liveCount == 2);

        // Spill from inline to heap, then grow heap again.
        values.push_back(values[0]);
        values.emplace_back(4);
        values.emplace_back(5);
        BOOST_TEST(TrackedValue::liveCount == 5);
        BOOST_TEST(values[0].value == 1);
        BOOST_TEST(values[2].value == 1);
        BOOST_TEST(values[4].value == 5);

        values.pop_back();
        BOOST_TEST(TrackedValue::liveCount == 4);

        values.clear();
        BOOST_TEST(TrackedValue::liveCount == 0);

        values.emplace_back(7);
        BOOST_TEST(TrackedValue::liveCount == 1);
    }
    BOOST_TEST(TrackedValue::liveCount == 0);

    SmallVector<std::string, 2> strings;
    strings.emplace_back("alpha");
    strings.emplace_back("beta");
    strings.push_back(strings[0]);
    BOOST_TEST(strings[2] == "alpha");
}

BOOST_AUTO_TEST_SUITE_END()
