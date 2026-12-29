// Light/dark mode: explicit schemes, the desktop preference read from the portal, and the JSON property.
// The portal is a fake one on a private D-Bus bus, so the test does not depend on the desktop of the user.
#include <cstdio>
#include <fstream>
#include <string>

#include "master.h"
#include "window.h"
#include "label.h"
#include "gtk/widget_impl.h"

static char const * PORTAL_NAME = "org.freedesktop.portal.Desktop";
static char const * PORTAL_PATH = "/org/freedesktop/portal/desktop";
static char const * PORTAL_XML =
	"<node><interface name='org.freedesktop.portal.Settings'>"
	"<method name='Read'><arg type='s' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='out'/></method>"
	"<signal name='SettingChanged'><arg type='s'/><arg type='s'/><arg type='v'/></signal>"
	"</interface></node>";

static GDBusConnection * portal_bus = NULL;
static GMutex portal_mutex;
static GCond portal_cond;
static bool portal_ready = false;

/** Answers Read() with "prefer dark", nested in two variants as the real portal does. */
static void on_portal_call(GDBusConnection *, gchar const *, gchar const *, gchar const *, gchar const *, GVariant *, GDBusMethodInvocation * call, gpointer)
{
	g_dbus_method_invocation_return_value(call, g_variant_new("(v)", g_variant_new_variant(g_variant_new_uint32(1))));
}

/** Runs the fake portal in its own thread: the library reads the preference with a blocking call. */
static gpointer portal_thread(gpointer address)
{
	GMainContext * context = g_main_context_new();
	g_main_context_push_thread_default(context);

	GDBusConnectionFlags flags = (GDBusConnectionFlags)(G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION);
	portal_bus = g_dbus_connection_new_for_address_sync((char const *)address, flags, NULL, NULL, NULL);
	GDBusNodeInfo * node = g_dbus_node_info_new_for_xml(PORTAL_XML, NULL);
	static GDBusInterfaceVTable const vtable = { on_portal_call, NULL, NULL, { 0 } };
	g_dbus_connection_register_object(portal_bus, PORTAL_PATH, node->interfaces[0], &vtable, NULL, NULL, NULL);
	GVariant * reply = g_dbus_connection_call_sync(portal_bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
		"RequestName", g_variant_new("(su)", PORTAL_NAME, 0), NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL);
	if (reply) g_variant_unref(reply);

	g_mutex_lock(&portal_mutex);
	portal_ready = true;
	g_cond_signal(&portal_cond);
	g_mutex_unlock(&portal_mutex);

	g_main_loop_run(g_main_loop_new(context, FALSE));
	return NULL;
}

/** Changes the preference of the fake desktop: 0 none, 1 dark, 2 light. */
static void change_preference(guint32 preference)
{
	g_dbus_connection_emit_signal(portal_bus, NULL, PORTAL_PATH, "org.freedesktop.portal.Settings", "SettingChanged",
		g_variant_new("(ssv)", "org.freedesktop.appearance", "color-scheme", g_variant_new_uint32(preference)), NULL);
}

/** Runs the main loop until the mode is the expected one, at most two seconds. */
static bool wait_dark(bool dark)
{
	for (int i = 0; i < 200 && xgui::Master::IsDarkMode() != dark; ++i) {
		while (g_main_context_iteration(NULL, FALSE)) {}
		g_usleep(10000);
	}
	return xgui::Master::IsDarkMode() == dark;
}

/** Returns true when the text of the widget is light, as on a dark background. */
static bool has_light_text(xgui::Widget * w)
{
	for (int i = 0; i < 30; ++i) {
		while (g_main_context_iteration(NULL, FALSE)) {}
		g_usleep(10000);
	}
	GdkRGBA color;
	gtk_widget_get_color(w->getImpl()->widget, &color);
	return (color.red + color.green + color.blue) / 3 > 0.5;
}

/** Prints the step when the condition is false; returns 1 on failure. */
static int expect(bool ok, char const * step)
{
	if (ok) return 0;
	std::fprintf(stderr, "%s failed\n", step);
	return 1;
}

int main(int argc, char ** argv)
{
	GTestDBus * bus = g_test_dbus_new(G_TEST_DBUS_NONE);
	// g_test_dbus_up() clears XDG_RUNTIME_DIR, where the socket of the Broadway display is
	std::string runtime_dir = g_get_user_runtime_dir();
	g_test_dbus_up(bus);
	g_setenv("XDG_RUNTIME_DIR", runtime_dir.c_str(), TRUE);
	g_thread_new("portal", portal_thread, (gpointer)g_test_dbus_get_bus_address(bus));
	g_mutex_lock(&portal_mutex);
	while (!portal_ready) g_cond_wait(&portal_cond, &portal_mutex);
	g_mutex_unlock(&portal_mutex);

	int failures = 0;
	xgui::Window * win = xgui::Master::CreateWindow();
	xgui::Label * label = xgui::Master::CreateLabel(win, "text");
	win->show();

	failures += expect(xgui::Master::GetColorScheme() == "system", "default scheme");
	failures += expect(xgui::Master::IsDarkMode() && has_light_text(label), "dark preference of the desktop at startup");
	change_preference(2);
	failures += expect(wait_dark(false) && !has_light_text(label), "desktop changed to light");
	change_preference(1);
	failures += expect(wait_dark(true), "desktop changed to dark");

	xgui::Master::SetColorScheme("light");
	failures += expect(!xgui::Master::IsDarkMode() && !has_light_text(label), "light scheme");
	change_preference(1);
	failures += expect(!has_light_text(label) && !xgui::Master::IsDarkMode(), "explicit scheme ignores the desktop");
	xgui::Master::SetColorScheme("dark");
	failures += expect(xgui::Master::IsDarkMode() && has_light_text(label), "dark scheme");
	xgui::Master::SetColorScheme("purple");
	failures += expect(xgui::Master::GetColorScheme() == "dark" && xgui::Master::IsDarkMode(), "unknown scheme ignored");

	std::string path = std::string(argc > 1 ? argv[1] : ".") + "/color_scheme.json";
	std::ofstream(path.c_str()) << "{\"type\": \"window\", \"color-scheme\": \"light\"}";
	xgui::Master::InitDynamicClasses();
	xgui::Object * loaded = xgui::Master::LoadJson(path, 0);
	std::string value;
	if (loaded) loaded->get("color-scheme", value);
	failures += expect(value == "light" && !xgui::Master::IsDarkMode(), "JSON property");

	// The choice of the application survives a new Master
	xgui::Master::Quit();
	xgui::Master::CreateWindow();
	failures += expect(xgui::Master::GetColorScheme() == "light" && !xgui::Master::IsDarkMode(), "scheme kept after Quit");
	return failures ? 1 : 0;
}
