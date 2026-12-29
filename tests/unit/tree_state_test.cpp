// Regression test: Tree keeps its state for rows GTK did not create yet, across sort() and when a node loses its children.
#include <cstdio>
#include <string>

#include "master.h"
#include "window.h"
#include "tree.h"
#include "model.h"
#include "callback.h"
#include "gtk/tree_impl.h"

static std::string events_log;

static int on_select(xgui::Widget *, std::string const &, int state) { events_log += "sel=" + std::to_string(state) + ";"; return 1; }
static int on_expand(xgui::Widget *, std::string const &, int state) { events_log += "exp=" + std::to_string(state) + ";"; return 1; }
static int compare_desc(xgui::Widget *, std::string const &a, std::string const &b) { return b.compare(a); }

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
	xgui::Tree * tree = xgui::Master::CreateTree(win, 0);
	GListModel * rows = G_LIST_MODEL(static_cast<xguimpl::Tree *>(tree->getImpl())->tree_model);

	// root: a (a1 (a11)), b
	xgui::Model * model = xgui::Master::CreateModel();
	model->appendChild("a");
	model->appendChild("b");
	xgui::Model * a = model->getChild(0);
	a->appendChild("a1");
	xgui::Model * a1 = a->getChild(0);
	a1->appendChild("a11");
	tree->setModel(model);

	int failures = 0;
	tree->check(a1, 0, true);
	failures += expect(tree->isChecked(a1, 0), "check a node below collapsed parents");
	tree->select(a1, 0, true);
	failures += expect(tree->isSelected(a1, 0) && g_list_model_get_n_items(rows) == 4, "select a node below collapsed parents");

	xgui::CppFTextStatusCallback select_cb(on_select), expand_cb(on_expand);
	xgui::CppFTextPairCallback compare_cb(compare_desc);
	tree->linkEvent("onselect", &select_cb);
	tree->linkEvent("onexpand", &expand_cb);
	tree->sort(model, &compare_cb);
	failures += expect(tree->isSelected(a1, 0) && g_list_model_get_n_items(rows) == 4, "sort keeps selection and expansion");
	failures += expect(tree->isChecked(a1, 0), "sort keeps the checks");
	failures += expect(events_log.empty(), "sort is not reported as a user change");

	a1->removeChild(0);
	GtkTreeListRow * row = GTK_TREE_LIST_ROW(g_list_model_get_item(rows, 2));
	failures += expect(row && !gtk_tree_list_row_is_expandable(row), "no expander without children");
	if (row) g_object_unref(row);
	a1->appendChild("a12");
	tree->expand(a1);
	failures += expect(g_list_model_get_n_items(rows) == 4, "expandable again with a new child");
	return failures ? 1 : 0;
}
