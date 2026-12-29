// Regression test: a box child expands only when asked, also if its descendants expand.
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "vbox.h"
#include "hbox.h"
#include "label.h"
#include "combobox.h"
#include "gtk/widget_impl.h"

static std::string events_log;

/** Compares a condition and prints the step on failure; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed (log '%s')\n", step, events_log.c_str());
	return 1;
}

int main()
{
	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::VBox * outer = xgui::Master::CreateVBox(win, 0, false);
	xgui::HBox * row = xgui::Master::CreateHBox(outer, 0, false);
	xgui::VBox * inner = xgui::Master::CreateVBox(row, 0, false);
	xgui::Label * label = xgui::Master::CreateLabel(inner, "x");
	xgui::Combobox * combo = xgui::Master::CreateCombobox(row, false);
	inner->setExpand(label, 1);

	int failures = 0;
	failures += expect(!gtk_widget_compute_expand(row->getImpl()->widget, GTK_ORIENTATION_VERTICAL), "row expanded by a descendant");
	failures += expect(!gtk_widget_compute_expand(combo->getImpl()->widget, GTK_ORIENTATION_HORIZONTAL), "combobox expanded by its content");
	row->setExpand(combo, 1);
	failures += expect(gtk_widget_compute_expand(combo->getImpl()->widget, GTK_ORIENTATION_HORIZONTAL), "expand on request");
	return failures ? 1 : 0;
}
