// Regression test: onchange of Entry and Combobox gets valid UTF-8 text (GTK positions count characters).
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "vbox.h"
#include "entry.h"
#include "combobox.h"
#include "model.h"
#include "callback.h"
#include "gtk/entry_impl.h"
#include "gtk/combobox_impl.h"

static std::string events_log;

static int on_text(xgui::Widget *, std::string const &text) { events_log += "[" + text + "]"; return 1; }

/** Compares a condition and prints the step on failure; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed (log '%s')\n", step, events_log.c_str());
	return 1;
}

/** Edits a text field holding two accented letters; returns the number of failures. */
static int check_edit(GtkWidget * field)
{
	GtkEditable * delegate = gtk_editable_get_delegate(GTK_EDITABLE(field));
	int failures = 0, pos = 1;
	events_log.clear();
	gtk_editable_insert_text(delegate, "X", 1, &pos);
	failures += expect(events_log == "[\u00e8X\u00e0]", "insert after an accented letter");
	events_log.clear();
	gtk_editable_delete_text(delegate, 0, 1);
	failures += expect(events_log == "[X\u00e0]", "delete an accented letter");
	return failures;
}

int main()
{
	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::VBox * box = xgui::Master::CreateVBox(win, 0, false);
	xgui::Entry * entry = xgui::Master::CreateEntry(box, "\u00e8\u00e0");
	xgui::Combobox * combo = xgui::Master::CreateCombobox(box, true);
	combo->set("text", "\u00e8\u00e0");

	xgui::CppFTextCallback text_cb(on_text);
	entry->linkEvent("onchange", &text_cb);
	combo->linkEvent("onchange", &text_cb);

	int failures = check_edit(entry->getImpl()->widget);
	failures += check_edit(static_cast<xguimpl::Combobox *>(combo->getImpl())->entry);

	// insertText counts characters too, and works at both ends
	std::string text;
	entry->set("text", "\u00e8\u00e0");
	entry->insertText("1", 1);
	entry->insertText("0", 0);
	entry->insertText("9", 4);
	entry->get("text", text);
	failures += expect(text == "0\u00e81\u00e09", "insertText");

	// Opening the list by code is not a submit
	xgui::Combobox * list = xgui::Master::CreateCombobox(box, false);
	xgui::Model * model = xgui::Master::CreateModel();
	model->appendChild("a");
	list->setModel(model);
	list->linkEvent("onsubmit", &text_cb);
	win->show();
	events_log.clear();
	list->popup();
	failures += expect(events_log.empty(), "popup is not a submit");
	list->popdown();
	return failures ? 1 : 0;
}
