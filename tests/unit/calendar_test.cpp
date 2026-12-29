// Regression test: the date property of Calendar selects year, month and day.
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "calendar.h"
#include "callback.h"

static std::string events_log;

static int on_change(xgui::Widget *, std::string const &date) { events_log += date + ";"; return 1; }

/** Compares a condition and prints the step on failure; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed (log '%s')\n", step, events_log.c_str());
	return 1;
}

/** Returns the date property of a calendar. */
static std::string date_of(xgui::Calendar * calendar)
{
	std::string date;
	calendar->get("date", date);
	return date;
}

int main()
{
	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::Calendar * calendar = xgui::Master::CreateCalendar(win);
	xgui::CppFTextCallback change_cb(on_change);
	calendar->linkEvent("onchange", &change_cb);

	int failures = 0;
	calendar->set("date", "2023-02-05");
	failures += expect(date_of(calendar) == "2023-2-5" && events_log == "2023-02-05;", "set a date");
	events_log.clear();
	calendar->set("date", "2024-01-31");
	failures += expect(date_of(calendar) == "2024-1-31" && events_log == "2024-01-31;", "day missing in the previous month");
	calendar->set("date", "2023-02-31");
	failures += expect(date_of(calendar) == "2024-1-31", "invalid date refused");
	return failures ? 1 : 0;
}
