//
// C++ Implementation: calendar_impl
//
// Description: 
//
//
// Author: Os3 s.r.l. <xgui@os3.it>, (C) 2005
//
// Copyright: See COPYING file that comes with this distribution
//
//

#include "calendar_impl.h"
#include "callback.h"
#include <cstdio>

namespace xguimpl
{
	Calendar::Calendar ( GtkWidget * real_w ) : Widget ( real_w ) {}
	Calendar::Calendar ( xgui::Container * parent ) : Widget ( gtk_calendar_new() ) { }
	Calendar::~Calendar() {}

	bool Calendar::linkEvent( std::string const &name )
	{
		if ( name == "onchange" ) {
			g_signal_connect ( G_OBJECT ( widget ), "day-selected", G_CALLBACK ( OnSelect ), this );
			return true;
		}

		return Widget::linkEvent(name);
	}

	bool Calendar::get_calendar_prop ( std::string const &name, std::string &vals )
	{
		if (name == "month") {
			vals = xgui::semantic_cast<std::string>(getMonth());
			return true;
		}
		else if (name == "day") {
			vals = xgui::semantic_cast<std::string>(getDay());
			return true;
		}
		else if (name == "year") {
			vals = xgui::semantic_cast<std::string>(getYear());
			return true;
		}
		else if (name == "date") {
			std::string year = xgui::semantic_cast<std::string>(getYear());
			std::string month = xgui::semantic_cast<std::string>(getMonth());
			std::string day = xgui::semantic_cast<std::string>(getDay());
	
			vals = year + "-" + month + "-" + day;
			return true;
		}

		return false;
	}

	bool Calendar::set_calendar_prop ( std::string const &name, const std::string &vals )
	{
		if (name == "month") {
			setMonth(xgui::semantic_cast<int>(vals));
			return true;
		}
		else if (name == "day") {
			setDay(xgui::semantic_cast<int>(vals));
			return true;
		}
		else if (name == "year") {
			setYear(xgui::semantic_cast<int>(vals));
			return true;
		}
		else if (name == "date") {
			int year = 0, month = 0, day = 0;
			if ( std::sscanf(vals.c_str(), "%d-%d-%d", &year, &month, &day) != 3 ) {
				XGUI_ERROR("Invalid calendar date '" << vals << "', expected year-month-day");
				return true;
			}
			setDate(year, month, day);
			return true;
		}

		return false;
	}
	
	int Calendar::getMonth()
	{
		int val;
		g_object_get(G_OBJECT(widget), "month", &val, NULL);
		return val+1;
	}
	
	int Calendar::getDay()
	{
		int val;
		g_object_get(G_OBJECT(widget), "day", &val, NULL);
		return val;
	}
	
	int Calendar::getYear()
	{
		int val;
		g_object_get(G_OBJECT(widget), "year", &val, NULL);
		return val;
	}
	
	void Calendar::setMonth(int val)
	{
		g_object_set(G_OBJECT(widget), "month", val-1, NULL);
	}
	
	void Calendar::setDay(int val)
	{
		g_object_set(G_OBJECT(widget), "day", val, NULL);
	}
	
	void Calendar::setYear(int val)
	{
		g_object_set(G_OBJECT(widget), "year", val, NULL);
	}

	void Calendar::setDate(int year, int month, int day)
	{
		bool valid = (year > 0) && (year <= 9999) && (month >= 1) && (month <= 12) && (day >= 1)
		          && g_date_valid_dmy((GDateDay)day, (GDateMonth)month, (GDateYear)year);
		if ( !valid ) {
			XGUI_ERROR("Invalid calendar date " << year << "-" << month << "-" << day);
			return;
		}
		if ( (year == getYear()) && (month == getMonth()) && (day == getDay()) ) return;

		// Every property must give a valid date: go through the first day, which exists in every month
		g_signal_handlers_block_by_func(widget, (void*)OnSelect, this);
		setDay(1);
		setYear(year);
		setMonth(month);
		setDay(day);
		g_signal_handlers_unblock_by_func(widget, (void*)OnSelect, this);
		OnSelect(widget, this);
	}

	void Calendar::OnSelect ( GtkWidget * w, Calendar * cal )
	{
		xgui::Callback * base_cb = cal->this_widget->getEvent("onchange");
		if (!base_cb) return;

		xgui::TextCallback * cb = dynamic_cast<xgui::TextCallback*>(base_cb);
		if (!cb) {
			DMESSAGE("onchange event of xgui::Calendar expected a TextCallback");
			return;
		}

		// Get the selected date in YYYY-MM-DD format
		int year = cal->getYear();
		int month = cal->getMonth();
		int day = cal->getDay();

		char date_str[32];
		snprintf(date_str, sizeof(date_str), "%04d-%02d-%02d", year, month, day);

		cb->call(cal->this_widget, std::string(date_str));
	}
}
