//
// C++ Interface: text_edit
//
// Description: UTF-8 helpers for the text validation of Entry, Spin and Combobox (GTK positions count characters, not bytes)
//
//

#ifndef _XGUI_TEXT_EDIT_H_
#define _XGUI_TEXT_EDIT_H_

#include <cstring>
#include <string>
#include <gtk/gtk.h>

namespace xguimpl
{
	/** Returns the byte offset of the character `pos` of a UTF-8 text; positions past the end (or negative) give its size. */
	static inline std::string::size_type utf8Offset(std::string const & text, int pos)
	{
		if ( (pos < 0) || (pos >= g_utf8_strlen(text.c_str(), -1)) ) return text.size();
		return g_utf8_offset_to_pointer(text.c_str(), pos) - text.c_str();
	}

	/** Returns the text of an editable as it will be once `length` bytes of `new_text` are inserted at the character `pos`. */
	static inline std::string textAfterInsert(GtkEditable * editable, char const * new_text, int length, int pos)
	{
		std::string text = gtk_editable_get_text(editable);
		text.insert(utf8Offset(text, pos), new_text, length < 0 ? std::strlen(new_text) : (std::string::size_type)length);
		return text;
	}

	/** Returns the text of an editable as it will be once the characters from `start` to `end` (-1: the end) are deleted. */
	static inline std::string textAfterDelete(GtkEditable * editable, int start, int end)
	{
		std::string text = gtk_editable_get_text(editable);
		std::string::size_type first = utf8Offset(text, start), last = utf8Offset(text, end);
		if ( last > first ) text.erase(first, last - first);
		return text;
	}
}

#endif

