/***********************************************************************
 *    created:    01/11/2012
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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

#include "CEGUI/SharedStringStream.h"
#include "CEGUI/PropertyHelper.h"
#include "CEGUI/Colour.h"
#include "CEGUI/ColourRect.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/falagard/XMLEnumHelper.h"
#include "CEGUI/Image.h"
#include "CEGUI/Rectf.h"
#include "CEGUI/Sizef.h"
#include "CEGUI/TypedProperty.h"
#include "CEGUI/views/ItemView.h"
#include "CEGUI/widgets/ListHeaderSegment.h"
#include "CEGUI/widgets/MenuBase.h"
#include "CEGUI/widgets/MultiColumnList.h"
#include "CEGUI/widgets/Spinner.h"
#include "CEGUI/widgets/TabControl.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/mpl/list.hpp>
#include <boost/test/unit_test.hpp>

#include <limits>
#include <set>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

namespace
{
template <typename T>
struct ValueSample
{
    const char* text;
    T value;
    bool isWritten = true; //!< False for other spellings that can only be read
};

template <typename T>
std::ostream& operator <<(std::ostream& stream, const ValueSample<T>& sample)
{
    return stream << "\"" << sample.text << "\"";
}

template <typename T>
void checkValue(const ValueSample<T>& sample)
{
    BOOST_TEST((PropertyHelper<T>::fromString(sample.text) == sample.value)); // the vectors of GLM cannot be printed
    if (sample.isWritten)
        BOOST_TEST(PropertyHelper<T>::toString(sample.value) == sample.text);
}

template <typename T>
void checkReadLikeAStream(const char* text)
{
    T value;
    std::stringstream stream(text);
    stream >> value;
    if (stream.fail())
        BOOST_CHECK_THROW(PropertyHelper<T>::fromString(text), InvalidRequestException);
    else
        BOOST_TEST(PropertyHelper<T>::fromString(text) == value);
}

// Spaces, a plus sign and text after the number are ignored, empty or incomplete numbers are 0
const ValueSample<std::int32_t> IntegerSamples[] = {
    {"0", 0}, {"1230", 1230}, {"-1230", -1230},
    {" 12", 12, false}, {"12 ", 12, false}, {"+12", 12, false}, {"12.7", 12, false}, {"", 0, false}, {"-", 0, false}};

const ValueSample<float> FloatSamples[] = {
    {"0", 0.f}, {"123", 123.f}, {"-123", -123.f}, {"123.1", 123.1f}, {"-123.1", -123.1f}, {"0.1", 0.1f}, {"0.33333334", 1.f / 3.f},
    {" 1.5", 1.5f, false}, {"+1.5", 1.5f, false}, {"1.5 2.5", 1.5f, false}, {".5", 0.5f, false}, {"5.", 5.f, false},
    {"1e3", 1000.f, false}, {".", 0.f, false}};

const ValueSample<double> DoubleSamples[] = {
    {"0", 0.0}, {"123", 123.0}, {"-123", -123.0}, {"123.1", 123.1}, {"-123.1", -123.1}, {"1e-05", 0.00001}};

const ValueSample<Colour> ColourSamples[] = {
    {"ffaa00c9", Colour(0xFFAA00C9)}, {"00000000", Colour(0x00000000)}, {"ffffffff", Colour(0xFFFFFFFF)}, {"00001234", Colour(0x00001234)},
    {"FFAA00C9", Colour(0xFFAA00C9), false}, {"ff", Colour(0x000000FF), false}, {" ffaa00c9", Colour(0xFFAA00C9), false},
    {"0xffaa00c9", Colour(0xFFAA00C9), false}, {"ffaa00c9 text", Colour(0xFFAA00C9), false}, {"", Colour(0xFF000000), false}};

const ValueSample<ColourRect> ColourRectSamples[] = {
    {"tl:ffaa00c9 tr:aac9ff00 bl:00000000 br:12345678",
        ColourRect(Colour(0xFFAA00C9), Colour(0xAAC9FF00), Colour(0x00000000), Colour(0x12345678))},
    {"00000000", ColourRect(Colour(0x00000000))}, {"ffffffff", ColourRect(Colour(0xFFFFFFFF))},
    {"", ColourRect(Colour(0xFF000000)), false}};

const ValueSample<UDim> UDimSamples[] = {
    {"{0.25,0}", UDim(0.25f, 0.f)}, {"{0.75,0}", UDim(0.75f, 0.f)}, {"{0.0078125,15}", UDim(0.0078125f, 15.f)}, {"{0,0}", UDim(0.f, 0.f)},
    {"{-123456.25,1234567}", UDim(-123456.25f, 1234567.f)},
    {"{0.0,0}", UDim(0.f, 0.f), false}, {"-1234567.25 1234567", UDim(-1234567.25f, 1234567.f), false}, {"", UDim(0.f, 0.f), false}};

const ValueSample<URect> URectSamples[] = {
    {"{{0.25,0},{0.25,0},{0.75,0},{0.75,0}}", URect(UDim(0.25f, 0.f), UDim(0.25f, 0.f), UDim(0.75f, 0.f), UDim(0.75f, 0.f))},
    {"{{0.25,7},{0.25,222},{0.0078125,15},{1,13}}", URect(UDim(0.25f, 7.f), UDim(0.25f, 222.f), UDim(0.0078125f, 15.f), UDim(1.f, 13.f))},
    {"{{-0.25,7},{0.25,222},{0.0078125,15},{1,13}}", URect(UDim(-0.25f, 7.f), UDim(0.25f, 222.f), UDim(0.0078125f, 15.f), UDim(1.f, 13.f))},
    {"{{0,0},{0,0},{0,0},{0,0}}", URect(UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f))},
    {"{{-123456.25,1234567},{1234567,1234567},{1234567,1234567},{1234567,1234567}}",
        URect(UDim(-123456.25f, 1234567.f), UDim(1234567.f, 1234567.f), UDim(1234567.f, 1234567.f), UDim(1234567.f, 1234567.f))},
    {"{{0.25,0},{0.25,0},{0.75,0},{0.75,0}", URect(UDim(0.25f, 0.f), UDim(0.25f, 0.f), UDim(0.75f, 0.f), UDim(0.75f, 0.f)), false},
    {"{{0.0,0},{0,0.0},{0,0},{0,0}}", URect(UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f)), false},
    {"{-1234567.25 1234567} {1234567 1234567} {1234567 1234567} {1234567 1234567}",
        URect(UDim(-1234567.25f, 1234567.f), UDim(1234567.f, 1234567.f), UDim(1234567.f, 1234567.f), UDim(1234567.f, 1234567.f)), false},
    {"", URect(UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f), UDim(0.f, 0.f)), false}};

const ValueSample<USize> USizeSamples[] = {
    {"{{0.25,0},{0.75,0}}", USize(UDim(0.25f, 0.f), UDim(0.75f, 0.f))},
    {"{{0.25,222},{0.0078125,15}}", USize(UDim(0.25f, 222.f), UDim(0.0078125f, 15.f))},
    {"{{0,0},{0,0}}", USize(UDim(0.f, 0.f), UDim(0.f, 0.f))},
    {"{{-123456.25,1234567},{1234567,1234567}}", USize(UDim(-123456.25f, 1234567.f), UDim(1234567.f, 1234567.f))},
    {"{{0.0,0},{0,0.0}}", USize(UDim(0.f, 0.f), UDim(0.f, 0.f)), false},
    {"{-1234567.25 1234567} {1234567 1234567}", USize(UDim(-1234567.25f, 1234567.f), UDim(1234567.f, 1234567.f)), false},
    {"", USize(UDim(0.f, 0.f), UDim(0.f, 0.f)), false}};

const ValueSample<Rectf> RectfSamples[] = {
    {"l:0.25 t:0.25 r:0.75 b:0.75", Rectf(0.25f, 0.25f, 0.75f, 0.75f)}, {"l:0 t:0.0078125 r:0.75 b:0", Rectf(0.f, 0.0078125f, 0.75f, 0.f)},
    {"l:0 t:0 r:0 b:0", Rectf(0.f, 0.f, 0.f, 0.f)}, {"l:-123456.25 t:1234567 r:1234567 b:1234567", Rectf(-123456.25f, 1234567.f, 1234567.f, 1234567.f)},
    {"", Rectf(0.f, 0.f, 0.f, 0.f), false}};

const ValueSample<Sizef> SizefSamples[] = {
    {"w:0.25 h:0.75", Sizef(0.25f, 0.75f)}, {"w:0.0078125 h:0", Sizef(0.0078125f, 0.f)}, {"w:0 h:0", Sizef(0.f, 0.f)},
    {"w:-123456.25 h:1234567", Sizef(-123456.25f, 1234567.f)}, {"", Sizef(0.f, 0.f), false}};

const float UnusualNumbers[] = {0.f, -0.f, 1.f, -2.5f, 0.1f, 1.f / 3.f, 1e-7f, 123456789.f, 3.4e38f, 1e-45f};

const char* const UnifiedTexts[] = {"{{0,1},{0.5,-2}}", " { { 0 , 1 } , { 0.5 , -2 } } ", "0 1 0.5 -2", "{0,1},{.5,-2.}", "{{0,+1},{5e-1,-2}}",
    "{{0,1},{0.5,-2}} text", "{{0 1}{0.5 -2", "{{0,1},{0.5}}", "{{0,a},{0.5,-2}}", "text", "{{0,1}", "{{0,1e99},{0,1}}", "{{nan,1},{0,1}}"};
}

BOOST_AUTO_TEST_SUITE(PropertyHelperTests)

BOOST_DATA_TEST_CASE(Integer, bdata::make(IntegerSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(Float, bdata::make(FloatSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(Double, bdata::make(DoubleSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(Colour, bdata::make(ColourSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(ColourRect, bdata::make(ColourRectSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(UDim, bdata::make(UDimSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(URect, bdata::make(URectSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(USize, bdata::make(USizeSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(Rectf, bdata::make(RectfSamples), sample)
{
    checkValue(sample);
}

BOOST_DATA_TEST_CASE(Sizef, bdata::make(SizefSamples), sample)
{
    checkValue(sample);
}

BOOST_AUTO_TEST_CASE(NumberLimits)
{
    using Int16 = CEGUI::PropertyHelper<std::int16_t>;
    using Int64 = CEGUI::PropertyHelper<std::int64_t>;
    using UInt64 = CEGUI::PropertyHelper<std::uint64_t>;

    BOOST_TEST(Int16::toString(-32768) == "-32768");
    BOOST_TEST(Int16::fromString("-32768") == -32768);
    BOOST_CHECK_THROW(Int16::fromString("32768"), CEGUI::InvalidRequestException);

    BOOST_TEST(Int64::toString(std::numeric_limits<std::int64_t>::min()) == "-9223372036854775808");
    BOOST_TEST(Int64::fromString("-9223372036854775808") == std::numeric_limits<std::int64_t>::min());

    BOOST_TEST(UInt64::toString(std::numeric_limits<std::uint64_t>::max()) == "18446744073709551615");
    BOOST_TEST(UInt64::fromString("18446744073709551615") == std::numeric_limits<std::uint64_t>::max());
    BOOST_CHECK_THROW(UInt64::fromString("18446744073709551616"), CEGUI::InvalidRequestException);
}

using EnumTypes = boost::mpl::list<CEGUI::HorizontalAlignment, CEGUI::VerticalAlignment, CEGUI::AspectMode,
    CEGUI::DefaultParagraphDirection, CEGUI::WindowUpdateMode, CEGUI::HorizontalFormatting, CEGUI::VerticalImageFormatting,
    CEGUI::HorizontalTextFormatting, CEGUI::VerticalTextFormatting, CEGUI::ItemListBase::SortMode, CEGUI::ViewSortMode,
    CEGUI::ScrollbarDisplayMode, CEGUI::TabControl::TabPanePosition, CEGUI::Spinner::TextInputMode,
    CEGUI::MultiColumnList::SelectionMode, CEGUI::ListHeaderSegment::SortDirection, CEGUI::MenubarDirection,
    CEGUI::FontSizeUnit, CEGUI::AutoScaledMode>;

//! A property without a receiver
template <typename T>
struct DetachedProperty : CEGUI::TypedProperty<T>
{
    DetachedProperty() : CEGUI::TypedProperty<T>("Test", "") {}
    CEGUI::Property* clone() const override { return new DetachedProperty; }
    void setNative_impl(CEGUI::PropertyReceiver*, typename CEGUI::PropertyHelper<T>::pass_type) override { BOOST_ERROR("set"); }
    typename CEGUI::PropertyHelper<T>::safe_method_return_type getNative_impl(const CEGUI::PropertyReceiver*) const override { return T(); }
};

BOOST_AUTO_TEST_CASE_TEMPLATE(EnumValuesAreListed, T, EnumTypes)
{
    using Helper = CEGUI::PropertyHelper<T>;
    const DetachedProperty<T> property;
    const auto& values = property.getAllowedValues();
    BOOST_TEST(values.size() >= 2u);

    std::set<CEGUI::String> names;
    for (const CEGUI::PropertyEnumValue& value : values)
    {
        BOOST_TEST(names.insert(value.name).second);
        BOOST_TEST(property.isValidValue(value.name));
        BOOST_TEST(CEGUI::String(Helper::toString(Helper::fromString(value.name))) == value.name);
    }
    BOOST_TEST(!property.isValidValue("__invalid__"));
    BOOST_TEST(!property.isValidValue(""));
}

template <typename T>
void checkValidity(std::initializer_list<const char*> valid, std::initializer_list<const char*> invalid)
{
    const DetachedProperty<T> property;
    BOOST_TEST(property.getAllowedValues().empty());
    for (const char* const text : valid)
    {
        BOOST_TEST(property.isValidValue(text), text);
        BOOST_CHECK_NO_THROW(CEGUI::PropertyHelper<T>::fromString(text));
    }
    for (const char* const text : invalid)
        BOOST_TEST(!property.isValidValue(text), text);
}

BOOST_AUTO_TEST_CASE(ValidityOfValues)
{
    checkValidity<bool>({"true", "false", "True", "False"}, {"", "yes", "1"});
    checkValidity<std::int32_t>({"", "-", "-5", " 7"}, {"abc", "99999999999"});
    checkValidity<std::uint32_t>({"", "5"}, {"abc"});
    checkValidity<float>({"", ".", "-0.5", "1e3"}, {"abc", "inf", "nan"});
    checkValidity<double>({"", "0.5"}, {"x"});
    checkValidity<CEGUI::UDim>({"", "{0,1}"}, {"x", "{a,b}"});
    checkValidity<CEGUI::UVector2>({"{{0,1},{1,0}}"}, {"x"});
    checkValidity<CEGUI::UVector3>({"{{0,1},{1,0},{0,0}}"}, {"x"});
    checkValidity<CEGUI::USize>({"{{0,1},{1,0}}"}, {"x"});
    checkValidity<CEGUI::URect>({"{{0,1},{1,0},{1,0},{1,0}}"}, {"x"});
    checkValidity<CEGUI::UBox>({"{top:{0,1},left:{0,1},bottom:{0,1},right:{0,1}}"}, {"x"});
    checkValidity<CEGUI::Colour>({"", "FF00FF00"}, {"notacolour"});
    checkValidity<CEGUI::ColourRect>({"FF00FF00", "tl:FF00FF00 tr:FF00FF00 bl:FF00FF00 br:FF00FF00"}, {"xyz", "tl:x"});
    checkValidity<CEGUI::Sizef>({"w:1 h:2"}, {"1 2"});
    checkValidity<CEGUI::Rectf>({"l:1 t:2 r:3 b:4"}, {"l:1"});
    checkValidity<glm::vec2>({"x:1 y:2"}, {"1"});
    checkValidity<glm::vec3>({"x:1 y:2 z:3"}, {"x:1 y:2"});
    checkValidity<glm::quat>({"w:1 x:0 y:0 z:0", "x:0 y:0 z:90"}, {"w:1", "z:90"});
    checkValidity<CEGUI::Image*>({"", "TaharezLook/MouseArrow"}, {"missing"});
    checkValidity<CEGUI::Font*>({"", "DejaVuSans-12"}, {"missing"});
    checkValidity<CEGUI::String>({"", "anything"}, {});
}

BOOST_AUTO_TEST_CASE(NumbersAreWrittenExactly)
{
    BOOST_TEST(CEGUI::PropertyHelper<float>::toString(0.0001f) == "0.0001");
    BOOST_TEST(CEGUI::PropertyHelper<float>::toString(1.f / 3.f) == "0.33333334");
    BOOST_TEST(CEGUI::PropertyHelper<double>::toString(0.1 + 0.2) == "0.30000000000000004");
    BOOST_TEST(CEGUI::PropertyHelper<double>::toString(1234567890.0) == "1.23456789e+09");
}

BOOST_DATA_TEST_CASE(InvalidColoursAreRejected, bdata::make({"text", "1ffaa00c9", "#ffaa00"}), text)
{
    BOOST_CHECK_THROW(PropertyHelper<CEGUI::Colour>::fromString(text), InvalidRequestException);
}

BOOST_AUTO_TEST_CASE(InvalidNumbersAreRejected)
{
    using Int = CEGUI::PropertyHelper<std::int32_t>;
    using Float = CEGUI::PropertyHelper<float>;
    using Double = CEGUI::PropertyHelper<double>;

    BOOST_CHECK_THROW(Int::fromString("abc"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Float::fromString("abc"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Float::fromString("inf"), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(Double::fromString("nan"), CEGUI::InvalidRequestException);
}

BOOST_DATA_TEST_CASE(UnifiedValuesAreWrittenExactly, bdata::make(UnusualNumbers) * bdata::make(UnusualNumbers), scale, offset)
{
    const CEGUI::URect rect(CEGUI::UVector2(CEGUI::UDim(scale, offset), CEGUI::UDim(offset, scale)), CEGUI::UVector2(CEGUI::UDim(offset, offset), CEGUI::UDim(scale, scale)));
    BOOST_TEST((CEGUI::PropertyHelper<CEGUI::URect>::fromString(CEGUI::PropertyHelper<CEGUI::URect>::toString(rect)) == rect));
}

BOOST_DATA_TEST_CASE(UnifiedValuesAreReadLikeAStream, bdata::make(UnifiedTexts), text)
{
    checkReadLikeAStream<CEGUI::USize>(text);
    checkReadLikeAStream<CEGUI::UVector2>(text);
}

BOOST_AUTO_TEST_CASE(Vectors)
{
    checkValue<glm::vec2>({"x:0.25 y:-3", glm::vec2(0.25f, -3.f)});
    checkValue<glm::vec3>({"x:0.25 y:-3 z:7", glm::vec3(0.25f, -3.f, 7.f)});
    BOOST_TEST((PropertyHelper<glm::vec3>::fromString("") == glm::vec3(0.f, 0.f, 0.f)));
    BOOST_CHECK_THROW(PropertyHelper<glm::vec3>::fromString("x:1 y:2"), InvalidRequestException);
}

BOOST_AUTO_TEST_CASE(Rotations)
{
    checkValue<glm::quat>({"w:0.5 x:0.25 y:-3 z:7", glm::quat(0.5f, 0.25f, -3.f, 7.f)});
    BOOST_TEST((PropertyHelper<glm::quat>::fromString("") == glm::quat(1.f, 0.f, 0.f, 0.f)));
    const glm::quat rotation = glm::quat(glm::radians(glm::vec3(-10.f, 20.f, -30.f)));
    BOOST_TEST((PropertyHelper<glm::quat>::fromString("x:10 y:-20 z:30") == rotation));
    BOOST_CHECK_THROW(PropertyHelper<glm::quat>::fromString("w:1 x:2"), InvalidRequestException);
}

BOOST_AUTO_TEST_CASE(ColoursAreWrittenInLowerCase)
{
    // A hexadecimal spinner leaves the shared stream in upper case
    SharedStringstream::GetPreparedStream() << std::uppercase;
    BOOST_TEST(PropertyHelper<CEGUI::Colour>::toString(CEGUI::Colour(0xFFAA00C9)) == "ffaa00c9");
    SharedStringstream::GetPreparedStream() << std::nouppercase;
}

BOOST_AUTO_TEST_SUITE_END()
