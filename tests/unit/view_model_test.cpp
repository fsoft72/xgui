// Regression test: replacing, clearing and refreshing the model of a view leaves no stale rows or selections.
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "list.h"
#include "tree.h"
#include "combobox.h"
#include "model.h"
#include "callback.h"
#include "gtk/list_impl.h"
#include "gtk/tree_impl.h"
#include "gtk/combobox_impl.h"

static std::string events_log;

/** Records onselect as "<state>;". */
static int on_select(xgui::Widget *, std::string const &, int state) { events_log += std::to_string(state) + ";"; return 1; }

/** Compares a condition and prints the step on failure; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed (log '%s')\n", step, events_log.c_str());
	return 1;
}

/** Creates a model with two children. */
static xgui::Model * new_model()
{
	xgui::Model * model = xgui::Master::CreateModel();
	model->appendChild("a");
	model->appendChild("b");
	return model;
}

/** Runs the model changes on a view whose rows are in `rows`; returns the number of failures. */
static int check_view(xgui::View * view, GListModel * rows)
{
	int failures = 0;
	xgui::Model * first = new_model();
	view->setModel(first);
	events_log.clear();

	view->select(first, 1, true);
	failures += expect(events_log == "1;", "select");
	view->refresh();
	events_log.clear();
	view->select(first, 1, true);
	failures += expect(events_log == "1;", "select again after refresh");

	// The view held the only reference: the nodes of the first model are deleted here
	xgui::Model * second = new_model();
	view->setModel(second);
	events_log.clear();
	view->select(second, 0, true);
	failures += expect(events_log == "1;", "select in the new model");

	view->setModel(0);
	failures += expect(g_list_model_get_n_items(rows) == 0, "no rows without a model");
	return failures;
}

int main()
{
	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::List * list = xgui::Master::CreateList(win, 0);
	list->addColumn(0, "c", "C", 100, "left");
	xgui::Window * tree_win = xgui::Master::CreateWindow();
	xgui::Tree * tree = xgui::Master::CreateTree(tree_win, 0);
	xgui::Window * combo_win = xgui::Master::CreateWindow();
	xgui::Combobox * combo = xgui::Master::CreateCombobox(combo_win, false);

	xgui::CppFTextStatusCallback select_cb(on_select);
	list->linkEvent("onselect", &select_cb);
	tree->linkEvent("onselect", &select_cb);

	int failures = 0;
	failures += check_view(list, G_LIST_MODEL(static_cast<xguimpl::List *>(list->getImpl())->store));
	failures += check_view(tree, G_LIST_MODEL(static_cast<xguimpl::Tree *>(tree->getImpl())->tree_model));

	combo->setModel(new_model());
	combo->setModel(0);
	failures += expect(g_list_model_get_n_items(G_LIST_MODEL(static_cast<xguimpl::Combobox *>(combo->getImpl())->items)) == 0, "combobox without a model");
	return failures ? 1 : 0;
}
