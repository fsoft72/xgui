// Regression test: Master::Quit() called by the onclose callback must end the application.
// GTK keeps a reference to the window while it emits "close-request", so gtk_window_destroy() alone does not
// emit "destroy" there, and Quit() waited forever for the window to go away.
#include <cstdio>
#include <unistd.h>

#include "master.h"
#include "window.h"
#include "vbox.h"
#include "button.h"
#include "combobox.h"
#include "list.h"
#include "tree.h"
#include "callback.h"
#include "definitions.h"
#include "gtk/widget_impl.h"

static int closed = 0;
static int destroyed = 0;

/** Quits the application, as the example viewer does. */
static int on_close(xgui::Widget *)
{
	++closed;
	xgui::Master::Quit();
	return xgui::EVT_PROPAGATE;
}

/** Counts the destroyed windows. */
static int on_destroy(xgui::Widget *)
{
	++destroyed;
	return xgui::EVT_PROPAGATE;
}

/** Closes the window passed as data, as its close button would. */
static gboolean close_window(gpointer data)
{
	gtk_window_close(GTK_WINDOW(data));
	return G_SOURCE_REMOVE;
}

int main()
{
	// Quit() used to loop without returning to the main loop, so only a signal can stop the test
	alarm(10);
	// Inner widgets used after GTK released them are reported as criticals
	g_log_set_always_fatal((GLogLevelFlags)(G_LOG_FATAL_MASK | G_LOG_LEVEL_CRITICAL));

	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::Window * other = xgui::Master::CreateWindow();
	xgui::VBox * box = xgui::Master::CreateVBox(win);
	xgui::Master::CreateButton(box, "Button");
	xgui::Master::CreateCombobox(box, false);
	xgui::Master::CreateCombobox(box, true);
	xgui::Master::CreateList(box, 0);
	xgui::Master::CreateTree(box, 0);

	xgui::CppFCallback close_cb(on_close);
	xgui::CppFCallback destroy_cb(on_destroy);
	win->linkEvent("onclose", &close_cb);
	win->linkEvent("ondestroy", &destroy_cb);
	other->linkEvent("ondestroy", &destroy_cb);
	win->show();
	other->show();

	g_timeout_add(200, close_window, win->getImpl()->widget);
	xgui::Master::Run();

	if (closed != 1 || destroyed != 2) {
		std::fprintf(stderr, "onclose called %d times, %d windows destroyed\n", closed, destroyed);
		return 1;
	}
	return 0;
}
