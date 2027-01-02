/***********************************************************************
    created:    Wed Aug 11 2010
    author:     Paul D Turner <paul@cegui.org.uk>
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
#ifndef _CEGUIChainedXMLHandler_h_
#define _CEGUIChainedXMLHandler_h_

#include "CEGUI/XMLHandler.h"
#include <memory>

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

// Start of CEGUI namespace section
namespace CEGUI
{
//! Abstract XMLHandler based class
class CEGUIEXPORT ChainedXMLHandler : public XMLHandler
{
public:
    ChainedXMLHandler();
    virtual ~ChainedXMLHandler();

    // XMLHandler overrides
    const String& getSchemaName() const override;
    const String& getDefaultResourceGroup() const override;
    void elementStart(const String& element, const XMLAttributes& attributes) override;
    void elementEnd(const String& element) override;

    //! returns whether this chained handler has completed.
    bool completed() const;

protected:
    //! Function that handles elements locally (used at end of handler chain)
    virtual void elementStartLocal(const String& element,
                                   const XMLAttributes& attributes) = 0;
    //! Function that handles elements locally (used at end of handler chain)
    virtual void elementEndLocal(const String& element) = 0;

    //! Sets the chained handler and takes ownership of it
    void setChainedHandler(std::unique_ptr<ChainedXMLHandler> handler);
    //! Sets a chained handler that is owned by someone else
    void setChainedHandler(ChainedXMLHandler& handler);

    //! clean up any chained handler.
    void cleanupChainedHandler();

    //! Keeps the chained handler alive, nullptr if someone else owns it
    std::unique_ptr<ChainedXMLHandler> d_ownedChainedHandler;
    //! chained xml handler object, nullptr if there is none
    ChainedXMLHandler* d_chainedHandler = nullptr;
    //! is the chained handler completed.
    bool d_completed = false;
};


} // End of  CEGUI namespace section

#if defined(_MSC_VER)
#   pragma warning(pop)
#endif

#endif  // end of guard _CEGUIChainedXMLHandler_h_

