// Regression test: a modal window can be destroyed while modalRun() is running.
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "callback.h"
#include "gtk/widget_impl.h"

static std::string events_log;

/** Compares a condition and prints the step on failure; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed (log '%s')\n", step, events_log.c_str());
	return 1;
}

/** Ends the modal window passed as data and destroys it, as an OK button callback would. */
static gboolean answer_and_destroy(gpointer data)
{
	xgui::Window * modal = (xgui::Window *)data;
	modal->modalReturn(7);
	xgui::Master::DestroyWidget(modal);
	return G_SOURCE_REMOVE;
}

/** Destroys the modal window passed as data. */
static gboolean destroy(gpointer data)
{
	xgui::Master::DestroyWidget((xgui::Window *)data);
	return G_SOURCE_REMOVE;
}

int main()
{
	xgui::Window * win = xgui::Master::CreateWindow();
	win->show();

	int failures = 0;
	xgui::Window * modal = xgui::Master::CreateWindow(win);
	g_idle_add(answer_and_destroy, modal);
	failures += expect(modal->modalRun() == 7, "answer kept");
	modal = xgui::Master::CreateWindow(win);
	g_idle_add(destroy, modal);
	failures += expect(modal->modalRun() == -1, "destroyed without an answer");
	return failures ? 1 : 0;
}
