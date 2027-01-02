/***********************************************************************
    created:    2nd July 2015
    author:     Lukas Meindl

    purpose:    Implementation of EditboxBase class widget
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2015 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/widgets/EditboxBase.h"
#include "CEGUI/widgets/Editbox.h"
#include "CEGUI/falagard/XMLEnumHelper.h" // for DefaultParagraphDirection property helper
#include "CEGUI/text/TextUtils.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/Clipboard.h"
#include "CEGUI/UndoHandler.h"
#include "CEGUI/CoordConverter.h"
#include "CEGUI/GUIContext.h"
#include "CEGUI/System.h"
#if defined(CEGUI_REGEX_MATCHER_PCRE2)
#   include "CEGUI/PCRE2RegexMatcher.h"
#elif defined(CEGUI_REGEX_MATCHER_PCRE)
#   include "CEGUI/PCRERegexMatcher.h"
#elif defined(CEGUI_REGEX_MATCHER_STD)
#   include "CEGUI/StdRegexMatcher.h"
#endif
#include <algorithm>
#include <string.h>

namespace CEGUI
{
const String EditboxBase::EventNamespace("EditboxBase");
const String EditboxBase::WidgetTypeName("CEGUI/EditboxBase");
const String EditboxBase::EventReadOnlyModeChanged("ReadOnlyModeChanged");
const String EditboxBase::EventTextMaskingEnabledChanged("TextMaskingEnabledChanged");
const String EditboxBase::EventTextMaskingCodepointChanged("TextMaskingCodepointChanged");
const String EditboxBase::EventMaximumTextLengthChanged("MaximumTextLengthChanged");
const String EditboxBase::EventDefaultParagraphDirectionChanged("DefaultParagraphDirectionChanged");
const String EditboxBase::EventCaretMoved("CaretMoved");
const String EditboxBase::EventTextSelectionChanged("TextSelectionChanged");
const String EditboxBase::EventEditboxFull("EditboxFull");
const String EditboxBase::EventValidationStringChanged("ValidationStringChanged");
const String EditboxBase::EventTextValidityChanged("TextValidityChanged");

//----------------------------------------------------------------------------//
static bool isSingleLetter(const String& text)
{
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)
    return !text.empty() && String::getCodePointSize(text[0]) == text.size();
#else
    return text.size() == 1;
#endif
}

//----------------------------------------------------------------------------//
static std::unique_ptr<RegexMatcher> createRegexMatcher()
{
#if defined(CEGUI_REGEX_MATCHER_PCRE2)
    return std::make_unique<PCRE2RegexMatcher>();
#elif defined(CEGUI_REGEX_MATCHER_PCRE)
    return std::make_unique<PCRERegexMatcher>();
#elif defined(CEGUI_REGEX_MATCHER_STD)
    return std::make_unique<StdRegexMatcher>();
#else
    return nullptr;
#endif
}

//----------------------------------------------------------------------------//
EditboxBase::EditboxBase(const String& type, const String& name)
    : Window(type, name)
    , d_maxTextLen(String().max_size())
    , d_undoHandler(new UndoHandler(this))
{
    d_renderedText.setHorizontalFormatting(HorizontalTextFormatting::LeftAligned);
    addEditboxBaseProperties();
}

//----------------------------------------------------------------------------//
EditboxBase::~EditboxBase()
{
}

//----------------------------------------------------------------------------//
RenderedText& EditboxBase::getRenderedText()
{
    updateRenderedText();
    return d_renderedText;
}

//----------------------------------------------------------------------------//
// The size of a UTF-8 string is in bytes, but MaxTextLength and masked texts count code points
static size_t countCodePoints(const String& text, size_t end = String::npos)
{
    end = std::min(end, text.size());
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)
    return std::count_if(text.begin(), text.begin() + end,
        [](auto ch) { return (static_cast<unsigned char>(ch) & 0xC0) != 0x80; });
#else
    return end;
#endif
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getRenderedTextIndex(size_t textIdx) const
{
    if (!d_textMaskingEnabled)
        return textIdx;

    return countCodePoints(getText(), textIdx) * String(1, static_cast<char32_t>(d_textMaskingCodepoint)).size();
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getTextIndexFromRenderedIndex(size_t renderedIdx) const
{
    if (!d_textMaskingEnabled || renderedIdx == String::npos)
        return renderedIdx;

    const size_t textLen = getText().size();
    size_t idx = 0;
    for (size_t left = renderedIdx / String(1, static_cast<char32_t>(d_textMaskingCodepoint)).size(); left > 0 && idx < textLen; --left)
        idx = getNextTextIndex(idx);
    return idx;
}

//----------------------------------------------------------------------------//
void EditboxBase::updateRenderedText()
{
    if (d_renderedTextDirty)
    {
        if (d_textMaskingEnabled)
        {
            const String maskedText(countCodePoints(getText()), static_cast<char32_t>(d_textMaskingCodepoint));
            d_renderedText.renderText(maskedText, nullptr, getEffectiveFont(), d_defaultParagraphDirection);
        }
        else if (!d_hasPendingEdit || !d_renderedText.updatePlainTextEdit(
            getText(), d_pendingEditPos, d_pendingRemovedLen, d_pendingInsertedLen,
            getEffectiveFont(), d_defaultParagraphDirection))
        {
            d_renderedText.renderText(getText(), nullptr, getEffectiveFont(), d_defaultParagraphDirection);
        }

        d_hasPendingEdit = false;
        d_renderedTextDirty = false;
        d_formattingDirty = true;
    }

    if (d_formattingDirty)
    {
        updateFormatting();
        invalidate();
        d_formattingDirty = false;
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::updateShownCursor()
{
    if (!d_guiContext || d_guiContext->getWindowContainingCursor() != this)
        return;

    if (!isReadOnly() && !isDisabled())
        d_guiContext->setCursorImage(getEffectiveCursor());
    else if (d_readOnlyCursorImage)
        d_guiContext->setCursorImage(d_readOnlyCursorImage);
    else
        d_guiContext->setCursorImage(d_guiContext->getDefaultCursorImage());
}

//----------------------------------------------------------------------------//
void EditboxBase::onCursorEnters(CursorInputEventArgs& e)
{
    updateShownCursor();
    Window::onCursorEnters(e);
}

//----------------------------------------------------------------------------//
void EditboxBase::setReadOnly(bool setting)
{
    if (d_readOnly == setting)
        return;

    d_readOnly = setting;
    WindowEventArgs args(this);
    onReadOnlyChanged(args);
        
    updateShownCursor();
}

//----------------------------------------------------------------------------//
void EditboxBase::setDragPanningEnabled(bool setting)
{
    if (d_dragPanningEnabled == setting)
        return;

    d_dragPanningEnabled = setting;
    if (!setting && d_dragPanning)
        releaseInput();
}

//----------------------------------------------------------------------------//
void EditboxBase::setEnabled(bool enabled)
{
    Window::setEnabled(enabled);

    updateShownCursor();
}

//----------------------------------------------------------------------------//
void EditboxBase::setTextMaskingEnabled(bool setting)
{
    if (d_textMaskingEnabled == setting)
        return;

    d_textMaskingEnabled = setting;

    d_renderedTextDirty = true;
    d_hasPendingEdit = false;
    ++d_textRevision;
    invalidate();

    WindowEventArgs args(this);
    onTextMaskingEnabledChanged(args);
}

//----------------------------------------------------------------------------//
void EditboxBase::setTextMaskingCodepoint(std::uint32_t codePoint)
{
    if (codePoint == d_textMaskingCodepoint)
        return;

    d_textMaskingCodepoint = codePoint;

    if (d_textMaskingEnabled)
    {
        d_renderedTextDirty = true;
        d_hasPendingEdit = false;
        ++d_textRevision;
        invalidate();
    }

    WindowEventArgs args(this);
    onTextMaskingCodepointChanged(args);
}

//----------------------------------------------------------------------------//
void EditboxBase::setMaxTextLength(size_t maxLen)
{
    if (d_maxTextLen == maxLen)
        return;

    d_maxTextLen = maxLen;

    // Trigger max length changed event
    WindowEventArgs args(this);
    onMaximumTextLengthChanged(args);

    // Trim string
    const auto& text = getText();
    if (countCodePoints(text) > d_maxTextLen)
    {
        size_t end = 0;
        for (size_t i = 0; i < d_maxTextLen; ++i)
            end = getNextTextIndex(end);
        setText(text.substr(0, end));
        d_undoHandler->clearUndoHistory();
        handleValidityChangeForString(getText());
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::setTextFormatting(HorizontalTextFormatting format)
{
    if (d_renderedText.getHorizontalFormatting() == format)
        return;

    d_renderedText.setHorizontalFormatting(decomposeHorizontalFormatting(format));
    d_formattingDirty = true;
    invalidate();
}

//----------------------------------------------------------------------------//
HorizontalTextFormatting EditboxBase::getTextFormatting() const
{
    return d_renderedText.getHorizontalFormatting();
}

//----------------------------------------------------------------------------//
void EditboxBase::setDefaultParagraphDirection(DefaultParagraphDirection defaultParagraphDirection)
{
    if (defaultParagraphDirection == d_defaultParagraphDirection)
        return;

    d_defaultParagraphDirection = defaultParagraphDirection;
    d_renderedTextDirty = true;
    d_hasPendingEdit = false;
    ++d_textRevision;
    invalidate();

    WindowEventArgs eventArgs(this);
    fireEvent(EventDefaultParagraphDirectionChanged, eventArgs, EventNamespace);
}

//----------------------------------------------------------------------------//
RegexMatchState EditboxBase::getStringMatchState(const String& str) const
{
    return d_validator ? d_validator->getMatchStateOfString(str) : RegexMatchState::Valid;
}

//----------------------------------------------------------------------------//
void EditboxBase::setValidator(RegexMatcher* validator)
{
    if (d_validator == validator)
        return;

    if (validator)
        d_ownValidator.reset();
    else
        d_ownValidator = createRegexMatcher();

    d_validator = validator ? validator : d_ownValidator.get();

    if (d_validator)
    {
        if (d_validationString.empty())
            setValidationString(".*"); // Default to accepting all characters
        else
            d_validator->setRegexString(d_validationString);
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::setValidationString(const String& validationString)
{
    if (validationString == d_validationString)
        return;

    if (!d_validator)
    {
        d_ownValidator = createRegexMatcher();
        d_validator = d_ownValidator.get();
    }

    if (d_validator)
        d_validator->setRegexString(validationString);

    d_validationString = validationString;

    WindowEventArgs args(this);
    onValidationStringChanged(args);

    handleValidityChangeForString(getText());
}

//----------------------------------------------------------------------------//
void EditboxBase::setCaretIndex(size_t caretPos)
{
    // Make sure new position is valid
    const auto textLen = getText().size();
    if (caretPos > textLen)
        caretPos = textLen;

    if (d_caretPos == caretPos)
        return;

    d_caretPos = caretPos;

    WindowEventArgs args(this);
    onCaretMoved(args);
}

//----------------------------------------------------------------------------//
void EditboxBase::setSelection(size_t startPos, size_t endPos)
{
    const auto textLen = getText().size();

    // Ensure selection start point is within the valid range
    if (startPos > textLen)
        startPos = textLen;

    // Ensure selection end point is within the valid range
    if (endPos > textLen)
        endPos = textLen;

    // Ensure start is before end
    if (startPos > endPos)
        std::swap(startPos, endPos);

    if (startPos != d_selectionStart || endPos != d_selectionEnd)
    {
        d_selectionStart = startPos;
        d_selectionEnd = endPos;

        WindowEventArgs args(this);
        onTextSelectionChanged(args);
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::setSelectionStart(size_t start_pos)
{
    setSelection(start_pos, start_pos + getSelectionLength());
}

//----------------------------------------------------------------------------//
void EditboxBase::setSelectionLength(size_t length)
{
    const auto start = getSelectionStart();
    setSelection(start, start + length);
}

//----------------------------------------------------------------------------//
void EditboxBase::clearSelection()
{
    if (getSelectionLength())
        setSelection(0, 0);
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getPrevTextIndex(size_t idx) const
{
    if (!idx)
        return 0;

    const String& text = getText();
    if (idx > text.size())
        idx = text.size();

#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_UTF_8
    return idx - 1;
#else
    String::codepoint_iterator caretIter(text.begin() + idx, text.begin(), text.end());
    --caretIter;
    return caretIter.getCodeUnitIndexFromStart();
#endif
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getNextTextIndex(size_t idx) const
{
    const String& text = getText();
    if (idx >= text.size())
        return text.size();

#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_UTF_8
    return idx + 1;
#else
    return idx + String::getCodePointSize(text[idx]);
#endif
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getWordJumpIndex(bool forward) const
{
    // Don't show where the words of a masked text are
    if (d_textMaskingEnabled)
        return forward ? getText().size() : 0;

    return forward ? TextUtils::getNextWordStartIndex(getText(), d_caretPos) :
        TextUtils::getWordStartIndex(getText(), d_caretPos);
}

//----------------------------------------------------------------------------//
bool EditboxBase::insertString(String&& strToInsert)
{
    if (isReadOnly() || strToInsert.empty())
        return false;

    const auto& text = getText();
    const size_t selectedCount = countCodePoints(text.substr(getSelectionStart(), getSelectionLength()));
    const size_t keptCount = countCodePoints(text) - selectedCount;
    if (keptCount + countCodePoints(strToInsert) > d_maxTextLen)
    {
        const size_t freeCount = d_maxTextLen - std::min(keptCount, d_maxTextLen);

        WindowEventArgs args(this);
        onEditboxFullEvent(args);
        if (!freeCount || isDestructionStarted())
            return false;

        // Insert only the characters that still fit
        size_t end = 0;
        for (size_t i = 0; i < freeCount && end < strToInsert.size(); ++i)
        {
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)
            end += String::getCodePointSize(strToInsert[end]);
#else
            ++end;
#endif
        }
        strToInsert = strToInsert.substr(0, end);
    }

    String tmp = text;

    UndoHandler::UndoAction undoDeleteSelection;
    const auto insertPos = getSelectionStart();
    const auto selLength = getSelectionLength();
    if (selLength)
    {
        undoDeleteSelection.d_type = UndoHandler::UndoActionType::Delete;
        undoDeleteSelection.d_startIdx = insertPos;
        undoDeleteSelection.d_text = tmp.substr(insertPos, selLength);

        tmp.erase(insertPos, selLength);
    }

    tmp.insert(insertPos, strToInsert);

    if (!handleValidityChangeForString(tmp))
        return false;

    UndoHandler::UndoAction undoInsert;
    undoInsert.d_type = UndoHandler::UndoActionType::Insert;
    undoInsert.d_startIdx = insertPos;
    undoInsert.d_text = std::move(strToInsert);

    // Record in the order of execution, undo replays it backwards
    const bool canIncremental = !d_renderedTextDirty && !d_textMaskingEnabled;
    const uint32_t revBefore = d_textRevision;
    const size_t insertedLen = undoInsert.d_text.size();
    if (d_undoHandler->applyText(tmp))
    {
        // An event handler may have changed the text again or updated d_renderedText
        if (canIncremental && d_renderedTextDirty && d_textRevision == revBefore + 1)
        {
            d_hasPendingEdit = true;
            d_pendingEditPos = insertPos;
            d_pendingRemovedLen = selLength;
            d_pendingInsertedLen = insertedLen;
        }
        if (selLength)
        {
            // Both are one step
            d_undoHandler->addUndoHistory(undoDeleteSelection);
            undoInsert.d_joinsPrevious = true;
        }
        if (isSingleLetter(undoInsert.d_text))
            d_undoHandler->addUndoHistoryLetter(undoInsert);
        else
            d_undoHandler->addUndoHistory(undoInsert);
    }

    clearSelection();
    setCaretIndex(insertPos + undoInsert.d_text.size());
    ensureCaretIsVisible();

    return true;
}

//----------------------------------------------------------------------------//
void EditboxBase::deleteRange(size_t start, size_t length)
{
    if (isReadOnly() || !length)
        return;

    const auto& text = getText();
    if (start >= text.size())
        return;

    length = std::min(length, text.size() - start);

    UndoHandler::UndoAction undoDelete;
    undoDelete.d_type = UndoHandler::UndoActionType::Delete;
    undoDelete.d_startIdx = start;
    undoDelete.d_text = text.substr(start, length);

    const auto end = start + length;

    String tmp;
    tmp.reserve(text.size() - length);
    if (start)
        tmp += text.substr(0, start);
    if (end < text.size())
        tmp += text.substr(end);

    if (!handleValidityChangeForString(tmp))
        return;

    setCaretIndex(start);
    clearSelection();
    ensureCaretIsVisible();

    const bool canIncremental = !d_renderedTextDirty && !d_textMaskingEnabled;
    const uint32_t revBefore = d_textRevision;
    if (d_undoHandler->applyText(tmp))
    {
        if (canIncremental && d_renderedTextDirty && d_textRevision == revBefore + 1)
        {
            d_hasPendingEdit = true;
            d_pendingEditPos = start;
            d_pendingRemovedLen = length;
            d_pendingInsertedLen = 0;
        }
        if (isSingleLetter(undoDelete.d_text))
            d_undoHandler->addUndoHistoryLetter(undoDelete);
        else
            d_undoHandler->addUndoHistory(undoDelete);
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::handleCaretMovement(size_t newIndex, bool select)
{
    if (select)
    {
        // Keep the end of the selection that is opposite of the caret
        if (!getSelectionLength())
            d_dragAnchorIdx = d_caretPos;
        else if (d_caretPos == getSelectionStart())
            d_dragAnchorIdx = getSelectionEnd();
        else if (d_caretPos == getSelectionEnd())
            d_dragAnchorIdx = getSelectionStart();
    }

    setCaretIndex(newIndex);
    ensureCaretIsVisible();

    if (select)
        setSelection(d_caretPos, d_dragAnchorIdx);
    else
        clearSelection();
}

//----------------------------------------------------------------------------//
bool EditboxBase::performCopy(Clipboard& clipboard) const
{
    if (!getSelectionLength())
        return false;

    clipboard.setText(getText().substr(getSelectionStart(), getSelectionLength()));
    return true;
}

//----------------------------------------------------------------------------//
bool EditboxBase::performCut(Clipboard& clipboard)
{
    if (isReadOnly())
        return false;

    if (!performCopy(clipboard))
        return false;

    deleteRange(getSelectionStart(), getSelectionLength());
    return true;
}

//----------------------------------------------------------------------------//
bool EditboxBase::performPaste(Clipboard& clipboard)
{
    return insertString(clipboard.getText());
}

//----------------------------------------------------------------------------//
void EditboxBase::onMouseButtonDown(MouseButtonEventArgs& e)
{
    Window::onMouseButtonDown(e);

    if (e.d_button == MouseButton::Left)
    {
        if (captureInput())
        {
            d_dragSelecting = true;
            d_dragAnchorIdx = getTextIndexFromPosition(e.d_localPos);
            clearSelection();
            setCaretIndex(d_dragAnchorIdx);
            ensureCaretIsVisible();
            ++e.handled;
        }
    }
    else if (e.d_button == MouseButton::Middle)
    {
        if (d_dragPanningEnabled)
        {
            activate();
            if (captureInput())
            {
                d_dragPanning = true;
                ++e.handled;
            }
        }
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::onMouseButtonUp(MouseButtonEventArgs& e)
{
    Window::onMouseButtonUp(e);

    if (e.d_button == MouseButton::Left || e.d_button == MouseButton::Middle)
    {
        // Actual handling happens in onCaptureLost
        releaseInput();
        ++e.handled;
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::onDoubleClick(MouseButtonEventArgs& e)
{
    const bool byLMB = e.d_button == MouseButton::Left;
    if (byLMB || !isReadOnly())
    {
        if (d_textMaskingEnabled)
        {
            handleSelectAll();
        }
        else
        {
            const auto& text = getText();
            // A double click at the start of a word selects that word, not the previous one
            const bool isBeforeWord = TextUtils::getWordEndIndex(text, d_caretPos) != d_caretPos;
            const auto start = TextUtils::getWordStartIndex(text,
                isBeforeWord ? getNextTextIndex(d_caretPos) : d_caretPos);
            const auto end = byLMB ?
                TextUtils::getWordEndIndex(text, d_caretPos) :
                TextUtils::getNextWordStartIndex(text, d_caretPos);
            setCaretIndex(end);
            setSelection(start, end);
        }

        ++e.handled;
    }

    Window::onDoubleClick(e);
}

//----------------------------------------------------------------------------//
void EditboxBase::onTripleClick(MouseButtonEventArgs& e)
{
    if (!d_textMaskingEnabled && e.d_button == MouseButton::Left)
    {
        // LMB selects only the current paragraph
        updateRenderedText();
        const auto start = d_renderedText.paragraphStartTextIndex(d_caretPos);
        setCaretIndex(d_renderedText.paragraphEndTextIndex(d_caretPos));
        setSelection(start, d_caretPos);
    }
    else
    {
        // Regular 'select all'
        handleSelectAll();
    }

    ++e.handled;

    Window::onTripleClick(e);
}

//----------------------------------------------------------------------------//
void EditboxBase::onCursorMove(CursorMoveEventArgs& e)
{
    Window::onCursorMove(e);

    if (d_dragSelecting)
    {
        setCaretIndex(getTextIndexFromPosition(e.d_localPos));
        setSelection(d_caretPos, d_dragAnchorIdx);
        ensureCaretIsVisible();
    }

    if (d_dragPanning)
    {
        setTextOffsetX(getTextOffsetX() - e.d_moveDelta.x);
        setTextOffsetY(getTextOffsetY() - e.d_moveDelta.y);
    }

    ++e.handled;
}

//----------------------------------------------------------------------------//
void EditboxBase::onCaptureLost(WindowEventArgs& e)
{
    d_dragSelecting = false;
    d_dragPanning = false;
    Window::onCaptureLost(e);
    ++e.handled;
}

//----------------------------------------------------------------------------//
void EditboxBase::onKeyDown(KeyEventArgs& e)
{
    if (!isEffectiveDisabled() && hasInputFocus())
    {
        // Handle Copy before key release, while the shortcut modifiers are still held.
        if (d_guiContext->isInputSemantic(SemanticValue::Copy, e))
        {
            performCopy(*System::getSingleton().getClipboard());
            ++e.handled;
        }
        else if (isReadOnly() && d_guiContext->isInputSemantic(SemanticValue::SelectAll, e))
        {
            handleSelectAll();
            ++e.handled;
        }
        else if (!isReadOnly())
            processKeyDownEvent(e);
    }

    Window::onKeyDown(e);
}

//----------------------------------------------------------------------------//
void EditboxBase::onKeyUp(KeyEventArgs& e)
{
    Window::onKeyUp(e);
}

//----------------------------------------------------------------------------//
void EditboxBase::processKeyDownEvent(KeyEventArgs& e)
{
    if (d_guiContext->isInputSemantic(SemanticValue::DeletePreviousCharacter, e))
    {
        if (getSelectionLength())
        {
            deleteRange(getSelectionStart(), getSelectionLength());
        }
        else
        {
            const size_t deleteStartPos = getPrevTextIndex(d_caretPos);
            deleteRange(deleteStartPos, d_caretPos - deleteStartPos);
        }
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::DeleteNextCharacter, e))
    {
        if (getSelectionLength())
            deleteRange(getSelectionStart(), getSelectionLength());
        else
            deleteRange(d_caretPos, getNextTextIndex(d_caretPos) - d_caretPos);
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::Cut, e))
    {
        if (!performCut(*System::getSingleton().getClipboard()))
            return;
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::Paste, e))
    {
        if (!performPaste(*System::getSingleton().getClipboard()))
            return;
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::Undo, e))
    {
        if (!performUndo())
            return;
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::Redo, e))
    {
        if (!performRedo())
            return;
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectAll, e))
        handleSelectAll();
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToPreviousCharacter, e))
        handleCaretMovement(getSelectionLength() ? getSelectionStart() : getPrevTextIndex(d_caretPos), false);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToNextCharacter, e))
        handleCaretMovement(getSelectionLength() ? getSelectionEnd() : getNextTextIndex(d_caretPos), false);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectPreviousCharacter, e))
        handleCaretMovement(getPrevTextIndex(d_caretPos), true);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectNextCharacter, e))
        handleCaretMovement(getNextTextIndex(d_caretPos), true);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToPreviousWord, e))
        handleCaretMovement(getWordJumpIndex(false), false);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToNextWord, e))
        handleCaretMovement(getWordJumpIndex(true), false);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectPreviousWord, e))
        handleCaretMovement(getWordJumpIndex(false), true);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectNextWord, e))
        handleCaretMovement(getWordJumpIndex(true), true);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToStartOfDocument, e))
        handleCaretMovement(0, false);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToEndOfDocument, e))
        handleCaretMovement(getText().size(), false);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectToStartOfDocument, e))
        handleCaretMovement(0, true);
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectToEndOfDocument, e))
        handleCaretMovement(getText().size(), true);
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToStartOfLine, e))
    {
        updateRenderedText();
        handleCaretMovement(getTextIndexFromRenderedIndex(d_renderedText.lineStartTextIndex(getRenderedTextIndex(d_caretPos))), false);
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::GoToEndOfLine, e))
    {
        updateRenderedText();
        handleCaretMovement(getTextIndexFromRenderedIndex(d_renderedText.lineEndTextIndex(getRenderedTextIndex(d_caretPos))), false);
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectToStartOfLine, e))
    {
        updateRenderedText();
        handleCaretMovement(getTextIndexFromRenderedIndex(d_renderedText.lineStartTextIndex(getRenderedTextIndex(d_caretPos))), true);
    }
    else if (d_guiContext->isInputSemantic(SemanticValue::SelectToEndOfLine, e))
    {
        updateRenderedText();
        handleCaretMovement(getTextIndexFromRenderedIndex(d_renderedText.lineEndTextIndex(getRenderedTextIndex(d_caretPos))), true);
    }
    else
    {
        return; // Not handled
    }

    ++e.handled;
}

//----------------------------------------------------------------------------//
void EditboxBase::onSized(ElementEventArgs& e)
{
    Window::onSized(e);
    d_formattingDirty = true;
}

//----------------------------------------------------------------------------//
void EditboxBase::onFontChanged(WindowEventArgs& e)
{
    Window::onFontChanged(e);

    if (d_renderedText.getDefaultFont() != getEffectiveFont())
    {
        d_renderedTextDirty = true;
        d_hasPendingEdit = false;
        ++d_textRevision;
        invalidate();
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::onTextChanged(WindowEventArgs& e)
{
    if (!d_undoHandler->isApplyingText())
        d_undoHandler->clearUndoHistory();

    Window::onTextChanged(e);

    clearSelection();

    // Make sure the caret is within the text
    const auto textLen = getText().size();
    if (d_caretPos > textLen)
        setCaretIndex(textLen);

    d_renderedTextDirty = true;
    d_hasPendingEdit = false;
    ++d_textRevision;
    invalidate();

    ++e.handled;

    // Check a text set by code, edits by the user were already checked
    if (!isDestructionStarted() && !d_undoHandler->isApplyingText())
    {
        RegexMatchState matchState = d_validatorMatchState;
        try { matchState = getStringMatchState(getText()); }
        catch (const Exception&) {} // For example a text that is too long for the matcher
        if (matchState != d_validatorMatchState)
            handleValidityChangeForString(getText());
    }
}

//----------------------------------------------------------------------------//
void EditboxBase::onCharacter(TextEventArgs& e)
{
    // NB: We are not calling the base class handler here because it propagates
    // inputs back up the window hierarchy, whereas, as a consumer of input
    // events, we want such propagation to cease with us regardless of whether
    // we actually handle the event.

    fireEvent(EventCharacterKey, e, Window::EventNamespace);

    const Font* const font = getEffectiveFont();
    if (e.handled || !hasInputFocus() || !font || !font->isCodepointAvailable(e.d_character))
        return;

    if (insertString(String(1, e.d_character)))
        ++e.handled;
}

//----------------------------------------------------------------------------//
void EditboxBase::handleSelectAll()
{
    d_dragAnchorIdx = 0;
    const auto textLen = getText().size();
    setSelection(0, textLen);
    setCaretIndex(textLen);
    ensureCaretIsVisible();
}

//----------------------------------------------------------------------------//
void EditboxBase::onReadOnlyChanged(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventReadOnlyModeChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onTextMaskingEnabledChanged(WindowEventArgs& e)
{
    fireEvent(EventTextMaskingEnabledChanged , e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onTextMaskingCodepointChanged(WindowEventArgs& e)
{
    fireEvent(EventTextMaskingCodepointChanged , e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onMaximumTextLengthChanged(WindowEventArgs& e)
{
    fireEvent(EventMaximumTextLengthChanged , e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onCaretMoved(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventCaretMoved, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onTextSelectionChanged(WindowEventArgs& e)
{
    invalidate();
    fireEvent(EventTextSelectionChanged , e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onEditboxFullEvent(WindowEventArgs& e)
{
    fireEvent(EventEditboxFull, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onValidationStringChanged(WindowEventArgs& e)
{
    fireEvent(EventValidationStringChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
void EditboxBase::onTextValidityChanged(RegexMatchStateEventArgs& e)
{
    fireEvent(EventTextValidityChanged, e, EventNamespace);
}

//----------------------------------------------------------------------------//
bool EditboxBase::performUndo()
{
    if (isReadOnly())
        return false;

    clearSelection();
    if (!d_undoHandler->undo(d_caretPos))
        return false;

    ensureCaretIsVisible();
    return true;
}

//----------------------------------------------------------------------------//
bool EditboxBase::performRedo()
{
    if (isReadOnly())
        return false;

    clearSelection();
    if (!d_undoHandler->redo(d_caretPos))
        return false;

    ensureCaretIsVisible();
    return true;
}

//----------------------------------------------------------------------------//
size_t EditboxBase::getTextIndexFromPosition(const glm::vec2& localPos)
{
    if (getText().empty())
        return 0;

    auto wr = static_cast<const EditboxWindowRenderer*>(d_windowRenderer);
    if (!wr)
        return 0;

    updateRenderedText();

    auto localPt = localPos - wr->getTextRenderArea().d_min + getTextOffset();
    if (dynamic_cast<const Editbox*>(this)) // Clicks above or below a single line of text are clicks on it
        localPt.y = std::max(0.f, std::min(localPt.y, d_renderedText.getExtents().d_height));

    float relPos = 0.f;
    const auto idx = getTextIndexFromRenderedIndex(d_renderedText.getTextIndexAtPoint(localPt, &relPos));
    return (relPos >= 0.5f) ? getNextTextIndex(idx) : idx;
}

//----------------------------------------------------------------------------//
bool EditboxBase::validateWindowRenderer(const WindowRenderer* renderer) const
{
    return dynamic_cast<const EditboxWindowRenderer*>(renderer) != nullptr;
}

//----------------------------------------------------------------------------//
bool EditboxBase::handleFontRenderSizeChange(const Font& font)
{
    const bool res = Window::handleFontRenderSizeChange(font);

    if (getEffectiveFont() == &font)
    {
        d_renderedTextDirty = true;
        d_hasPendingEdit = false;
        ++d_textRevision;
        invalidate();
        return true;
    }

    return res;
}

//----------------------------------------------------------------------------//
bool EditboxBase::handleValidityChangeForString(const String& str)
{
    d_validatorMatchState = getStringMatchState(str);

    // Send an event even if validity didn't actually change. Handler logic
    // may read other variables and alter its response.
    RegexMatchStateEventArgs args(this, d_validatorMatchState);
    onTextValidityChanged(args);

    // Accept changes if they pass regex or if a user accepted them through an event handler
    return (args.handled > 0 || d_validatorMatchState == RegexMatchState::Valid);
}

//----------------------------------------------------------------------------//
void EditboxBase::addEditboxBaseProperties()
{
    const String& propertyOrigin = WidgetTypeName;

    CEGUI_DEFINE_PROPERTY(EditboxBase, bool,
        "ReadOnly", "Property to get/set the read-only setting for the Editbox.  Value is either \"true\" or \"false\".",
        &EditboxBase::setReadOnly, &EditboxBase::isReadOnly, false
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, bool,
        "DragPanningEnabled", "Enables panning by dragging with Middle mouse button. Value is either \"true\" or \"false\".",
        &EditboxBase::setDragPanningEnabled, &EditboxBase::isDragPanningEnabled, true
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, bool,
        "TextMaskingEnabled", "Property to get/set the mask text setting for the Editbox.  Value is either \"true\" or \"false\".",
        &EditboxBase::setTextMaskingEnabled, &EditboxBase::isTextMaskingEnabled, false
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, std::uint32_t,
        "TextMaskingCodepoint", "Property to get/set the UTF-32 codepoint value used for masking text. "
        "Value is 32 bit unsigned integer representing an UTF-32 codepoint.",
        &EditboxBase::setTextMaskingCodepoint, &EditboxBase::getTextMaskingCodepoint,
        42
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, size_t,
        "CaretIndex", "Property to get/set the current caret index.  Value is \"[uint]\".",
        &EditboxBase::setCaretIndex, &EditboxBase::getCaretIndex, 0
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, size_t,
        "SelectionStart", "Property to get/set the zero based index of the selection start position within the text.  Value is \"[uint]\".",
        &EditboxBase::setSelectionStart, &EditboxBase::getSelectionStart, 0
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, size_t,
        "SelectionLength", "Property to get/set the length of the selection (as a count of the number of code points selected).  Value is \"[uint]\".",
        &EditboxBase::setSelectionLength, &EditboxBase::getSelectionLength, 0
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, size_t,
        "MaxTextLength", "Property to get/set the the maximum allowed text length (as a count of code points).  Value is \"[uint]\".",
        &EditboxBase::setMaxTextLength, &EditboxBase::getMaxTextLength, String().max_size()
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, Image*,
        "ReadOnlyCursorImage", "Property to get/set the mouse cursor image "
        "for the EditBox when in Read-only mode.  Value should be \"imageset/image_name\". "
        "Value is the image to use.",
        &EditboxBase::setReadOnlyCursorImage, &EditboxBase::getReadOnlyCursorImage, nullptr
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, HorizontalTextFormatting,
        "TextFormatting", "Property to get/set the horizontal formatting mode. "
        "Value is one of HorizontalTextFormatting enum",
        &EditboxBase::setTextFormatting, &EditboxBase::getTextFormatting,
        HorizontalTextFormatting::LeftAligned);
    CEGUI_DEFINE_PROPERTY(EditboxBase, DefaultParagraphDirection,
        "DefaultParagraphDirection", "Property to get/set the default paragraph direction. "
        "It sets the default order of the words in a paragraph, which is relevant when having sentences in "
        "a RightToLeft language that may start with a word (or to be specific: first character of a word) "
        "from a LeftToRight language. "
        "Example: If the mode is set to Automatic and the first word of a paragraph in Hebrew is a German "
        "company name, written in German alphabet, the German word will end up left, whereas the rest of "
        "the Hebrew sentences starts from the righ, continuing towards the left. With the setting RightToLeft "
        "the sentence will start on the very right with the German word, as would be expected in a mainly "
        "RightToLeft written paragraph. If the language of the UI user is known, then either LeftToRight "
        "or RightToLeft should be chosen for the paragraphs. Default is LeftToRight."
        "Value is one of \"LeftToRight\", \"RightToLeft\" or \"Automatic\".",
        &EditboxBase::setDefaultParagraphDirection, &EditboxBase::getDefaultParagraphDirection,
        DefaultParagraphDirection::LeftToRight
    );
    CEGUI_DEFINE_PROPERTY(EditboxBase, String,
        "ValidationString", "Property to get/set the validation string Editbox.  Value is a text string.",
        &EditboxBase::setValidationString, &EditboxBase::getValidationString, ".*"
    );
}

}
