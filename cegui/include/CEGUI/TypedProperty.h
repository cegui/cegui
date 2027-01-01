/***********************************************************************
    created:    24/11/2010
    author:     Martin Preisler
    
    purpose:    Defines the TypedProperty base class which allows native
                property setting / getting whilst still falling back
                to Strings gracefully
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2010 Paul D Turner & The CEGUI Development Team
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
#ifndef _CEGUITypedProperty_h_
#define _CEGUITypedProperty_h_

#include "CEGUI/Property.h"
#include "CEGUI/PropertyHelper.h"
#include "CEGUI/Exceptions.h"

#include <algorithm>
#include <type_traits>
#include <utility>

namespace CEGUI
{

//! Checks whether values of a type can be compared
template<typename T, typename = void>
struct HasEqualityOperator : std::false_type {};
template<typename T>
struct HasEqualityOperator<T, std::void_t<decltype(std::declval<const T&>() == std::declval<const T&>())>> : std::true_type {};

//! Checks whether a PropertyHelper has the function getAllowedValues()
template<typename Helper, typename = void>
struct HasAllowedPropertyValues : std::false_type {};
template<typename Helper>
struct HasAllowedPropertyValues<Helper, std::void_t<decltype(Helper::getAllowedValues())>> : std::true_type {};

//! Checks whether a PropertyHelper has the function isValidString()
template<typename Helper, typename = void>
struct HasIsValidString : std::false_type {};
template<typename Helper>
struct HasIsValidString<Helper, std::void_t<decltype(Helper::isValidString(String()))>> : std::true_type {};

/*!
\brief base class for properties able to do native set/get

\todo I split this from CEGUIProperty.h to avoid bloating it with PropertyHelper,
I also split it from TplProperty since it can be used outside of that.
Is that the "right thing" to do?
*/
template<typename T>
class TypedProperty : public Property
{
public:
    typedef PropertyHelper<T> Helper;
    
    // TODO: do we want less bug prone code but a bit slower (string conversion for default values at construction) or faster
    //       but more typo prone (passing string default value)?
    TypedProperty(const String& name, const String& help, const String& origin = "Unknown",
                  typename Helper::pass_type defaultValue = T(), bool writesXML = true):
        Property(name, help, Helper::toString(defaultValue), writesXML, Helper::getDataTypeName(), origin)
    {}
    
    virtual ~TypedProperty()
    {}
    
    //! \copydoc Property::get
    String get(const PropertyReceiver* receiver) const override
    {
        return Helper::toString(getNative(receiver));
    }

    //! \copydoc Property::set
    void set(PropertyReceiver* receiver, const String& value) override
    {
        setNative(receiver, Helper::fromString(value));
    }

    //! Copies the value without a conversion to text, equal values are not set again.
    void copyValue(const PropertyReceiver* source, PropertyReceiver* target) override
    {
        const typename Helper::safe_method_return_type value = getNative(source);
        if constexpr (HasEqualityOperator<typename Helper::safe_method_return_type>::value)
            if (value == getNative(target))
                return;

        setNative(target, value);
    }

    //! \copydoc Property::isValidValue
    bool isValidValue(const String& value) const override
    {
        if constexpr (HasIsValidString<Helper>::value)
        {
            return Helper::isValidString(value);
        }
        else if constexpr (HasAllowedPropertyValues<Helper>::value)
        {
            const auto& values = Helper::getAllowedValues();
            return std::any_of(values.begin(), values.end(),
                [&value](const PropertyEnumValue& allowed) { return allowed.name == value; });
        }
        else
        {
            try
            {
                Helper::fromString(value);
                return true;
            }
            catch (const Exception&)
            {
                return false;
            }
        }
    }

    //! \copydoc Property::getAllowedValues
    const std::vector<PropertyEnumValue>& getAllowedValues() const override
    {
        if constexpr (HasAllowedPropertyValues<Helper>::value)
            return Helper::getAllowedValues();
        else
            return Property::getAllowedValues();
    }

    /*!
    \brief native set method, sets the property given a native type
    
    \see Property::set
    */
    virtual void setNative(PropertyReceiver* receiver, typename Helper::pass_type value)
    {
        if (isWritable())
            setNative_impl(receiver,value);
        else
            throw InvalidRequestException(String("Property ") + d_origin + ":" + d_name + " is not writable!");
    }
    /*!
    \brief native get method, returns the native type by copy
    
    \see Property::get
    */
    virtual typename Helper::safe_method_return_type getNative(const PropertyReceiver* receiver) const
    {
        if (isReadable())
            return getNative_impl(receiver);
        else
            throw InvalidRequestException(String("Property ") + d_origin + ":" + d_name+" is not readable!");
    }
protected:
    virtual void setNative_impl(PropertyReceiver* receiver, typename Helper::pass_type value) = 0;
    virtual typename Helper::safe_method_return_type getNative_impl(const PropertyReceiver* receiver) const = 0;
};

} // End of  CEGUI namespace section

#endif  // end of guard _CEGUITypedProperty_h_
