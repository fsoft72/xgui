// Every JSON example must load into an object, use only existing properties and build its menus.
#include <cstdio>
#include <dirent.h>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "master.h"
#include "object.h"
#include "window.h"
#include "menu.h"
#include "gtk/menu_impl.h"

/** Loads a JSON file and appends to errors what the loader printed on std::cerr. */
static xgui::Object * load(std::string const &path, std::string &errors)
{
	std::ostringstream captured;
	std::streambuf * old = std::cerr.rdbuf(captured.rdbuf());
	xgui::Object * o = xgui::Master::LoadJson(path, 0);
	std::cerr.rdbuf(old);
	errors = captured.str();
	return o;
}

/** Returns the number of sections in the submenu of a top level menu, -1 if there is none. */
static int count_sections(xgui::Menu * menu, int pos)
{
	xguimpl::Menu * impl = static_cast<xguimpl::Menu *>(menu->getImpl());
	if (pos >= g_menu_model_get_n_items(G_MENU_MODEL(impl->root))) return -1;
	GMenuModel * submenu = g_menu_model_get_item_link(G_MENU_MODEL(impl->root), pos, G_MENU_LINK_SUBMENU);
	if (!submenu) return -1;
	int n = g_menu_model_get_n_items(submenu);
	g_object_unref(submenu);
	return n;
}

/** Prints the step when the condition is false; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed\n", step);
	return 1;
}

/** Checks the menus of examples 13 and 15: items, separators and check items. */
static int check_menus(std::string const &dir)
{
	std::string errors;
	int failures = 0;

	xgui::Window * editor = dynamic_cast<xgui::Window*>(load(dir + "/13-menu-toolbar-app.json", errors));
	xgui::Menu * menu = editor ? editor->getMenu() : 0;
	failures += expect(menu != 0, "13: window menu");
	if (menu) {
		failures += expect(menu->getItemText("exit_item") == "Exit", "13: item after a separator");
		failures += expect(count_sections(menu, 0) == 2, "13: separator in File");
		failures += expect(count_sections(menu, 1) == 2, "13: separator in Edit");
		menu->checkItem("toolbar_check");
		failures += expect(menu->isItemChecked("toolbar_check"), "13: check item");
		failures += expect(!menu->isItemChecked("statusbar_check"), "13: other check item");
	}

	xgui::Window * project = dynamic_cast<xgui::Window*>(load(dir + "/15-multi-tab-application.json", errors));
	menu = project ? project->getMenu() : 0;
	failures += expect(menu != 0, "15: window menu");
	if (menu) {
		failures += expect(count_sections(menu, 0) == 3, "15: separators in Project");
		failures += expect(menu->getItemText("recent2") == "Mobile App v2", "15: nested submenu");
	}
	return failures;
}

int main(int argc, char ** argv)
{
	std::string dir = std::string(argc > 2 ? argv[2] : ".") + "/examples";
	xgui::Master::InitDynamicClasses();

	DIR * d = opendir(dir.c_str());
	if (!d) {
		std::fprintf(stderr, "cannot open %s\n", dir.c_str());
		return 1;
	}

	int failures = 0;
	int loaded = 0;
	for (dirent * e = readdir(d); e != NULL; e = readdir(d)) {
		std::string name = e->d_name;
		if (name.size() < 5 || name.substr(name.size() - 5) != ".json") continue;

		std::string errors;
		xgui::Object * o = load(dir + "/" + name, errors);
		if (errors.find("not available property") != std::string::npos || errors.find("Cannot create") != std::string::npos
			|| errors.find("Unable to find") != std::string::npos) {
			std::fprintf(stderr, "%s has errors:\n%s", name.c_str(), errors.c_str());
			++failures;
		}
		if (!o) {
			std::fprintf(stderr, "%s did not load\n", name.c_str());
			++failures;
		}
		else
			++loaded;
	}
	closedir(d);

	if (loaded == 0) {
		std::fprintf(stderr, "no example loaded\n");
		return 1;
	}
	failures += check_menus(dir);
	return failures ? 1 : 0;
}
