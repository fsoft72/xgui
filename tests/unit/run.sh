#!/bin/bash
# Headless regression checks for the xgui core. Run from anywhere: tests/unit/run.sh
# Each check prints PASS/FAIL; the script exits non-zero if any check fails.

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT" || exit 1

CPP=${CPP:-g++}
GTK_FLAGS=$(pkg-config gtk4 --cflags)
INCLUDES="-I$ROOT/xgui -I$ROOT/xgui/gtk $GTK_FLAGS"
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
FAILED=0

# check NAME CMD... : run CMD and report PASS/FAIL
check() {
	local name="$1"; shift
	if "$@" > "$OUT/log" 2>&1; then
		echo "PASS: $name"
	else
		echo "FAIL: $name"; grep -v "Appending Child" "$OUT/log" | tail -20; FAILED=1
	fi
}

# Item: format string vulnerability in MessageDialog
check "master_impl has no non-literal printf format" \
	$CPP -fsyntax-only -Wformat -Werror=format-nonliteral -Werror=format-security $INCLUDES xgui/gtk/master_impl.cpp

# Item: release builds (no -D_DEBUG) must compile
check "core and GTK sources compile without -D_DEBUG" \
	bash -c "for f in xgui/*.cpp xgui/gtk/*.cpp; do $CPP -fsyntax-only -w $INCLUDES \$f || exit 1; done"

# Item: Master::threaded must be initialized in the constructor
check "xguimpl::Master initializes threaded" \
	grep -Pzq "Master\(xgui::Master \* master\)\s*:\s*threaded\(false\)" xgui/gtk/master_impl.cpp

# GUI checks run on a headless GTK Broadway display (needs gtk4-broadwayd). Portals are disabled, otherwise
# the file dialogs would open on the desktop of the user through xdg-desktop-portal. A hanging test fails after 60s.
BROADWAY_PORT=:97
_gui_check() {
	local name="$1" src="$2"; shift 2
	if [ -z "$LIB_BUILT" ]; then
		command -v gtk4-broadwayd > /dev/null || { echo "FAIL: gtk4-broadwayd not found (Debian/Ubuntu package libgtk-4-bin), GUI checks cannot run"; exit 1; }
		make -B -j8 -f Makefile.gtk lib CPPFLAGS="-g -w -fPIC -D_DEBUG -O0 -D_GLIBCXX_ASSERTIONS" > "$OUT/lib.log" 2>&1 || { echo "FAIL: libxgui build"; tail -20 "$OUT/lib.log"; FAILED=1; return; }
		gtk4-broadwayd $BROADWAY_PORT > /dev/null 2>&1 &
		BROADWAYD_PID=$!
		trap 'kill $BROADWAYD_PID 2>/dev/null; rm -rf "$OUT"' EXIT
		sleep 1
		LIB_BUILT=1
	fi
	$CPP -w -D_DEBUG $INCLUDES "$src" "$@" -L"$ROOT" -lxgui -Wl,-rpath,"$ROOT" $(pkg-config gtk4 --libs) -o "$OUT/gui_test" \
		&& check "$name" env GDK_BACKEND=broadway BROADWAY_DISPLAY=$BROADWAY_PORT GDK_DEBUG=no-portals timeout 60 "$OUT/gui_test" "$OUT" "$ROOT"
}

# Item: selection must map to the right model node after sort()
_gui_check "list selection maps to model after sort" tests/unit/list_sort_test.cpp

# Item: malformed JSON must not crash LoadJson
_gui_check "LoadJson survives malformed JSON" tests/unit/json_loader_test.cpp

# Item: "focused" property must grab focus
_gui_check "focused property grabs focus" tests/unit/focus_test.cpp

# Item: mouse and key events go through GTK 4 event controllers
_gui_check "mouse and key events use event controllers" tests/unit/event_controller_test.cpp

# Item: column lookup must not fall back to the last column
_gui_check "list column lookup and sort column index" tests/unit/list_columns_test.cpp

# Item: unknown model nodes must not insert empty iterators into iter_map
_gui_check "list ignores nodes without a GTK row" tests/unit/iter_map_test.cpp

# Item: Model::removeChild bounds check
_gui_check "Model::removeChild ignores bad positions" tests/unit/model_test.cpp

# Item: dialogs without a parent window must not crash
_gui_check "dialogs work without a parent window" tests/unit/dialog_test.cpp

# Item: JSON loader must stop at a node whose create() failed
_gui_check "LoadJson skips children of failed nodes" tests/unit/json_failed_create_test.cpp

# Item: Master::Quit must reset the singleton
_gui_check "Master::Quit does not leave a dangling singleton" tests/unit/quit_test.cpp

# Item: row style handling shared by List and Tree
_gui_check "list and tree rows carry their style" tests/unit/row_style_test.cpp

# Item: tree views must not be wrapped in a viewport
_gui_check "list and tree views are not wrapped in a viewport" tests/unit/scroll_test.cpp

# Item: addColumn must not rebuild the store every time
_gui_check "addColumn batches store rebuilds" tests/unit/add_column_test.cpp

# GTK 4 port: List rows on GtkColumnView
_gui_check "list checkboxes, removed rows and header clicks" tests/unit/list_rows_test.cpp
_gui_check "tree rows, expansion, checks, sort and selection" tests/unit/tree_test.cpp
_gui_check "combobox drop down and editable entry" tests/unit/combobox_test.cpp

# Item: OnSelect must keep the selection cache correct
_gui_check "list selection cache follows selection changes" tests/unit/selection_test.cpp

# Item: onenable/ondisable must not be inverted
_gui_check "onenable and ondisable fire for the new state" tests/unit/enable_test.cpp

# Item: JSON numbers must keep their textual form
_gui_check "JSON numbers are not turned into 200.000000" tests/unit/json_numbers_test.cpp

# Item: dump() must escape attribute values
_gui_check "dump escapes attribute values" tests/unit/dump_test.cpp

# Item: the dead XML pipeline must stay removed
check "XML load/save/DTD API is removed" \
	bash -c '! grep -rEq "LoadXml|SaveXml|GenerateDTD|ParseXmlNode" xgui pywrap tests/plan'

# Item: menu items with icons keep their text accessors
_gui_check "menu item with icon keeps working" tests/unit/menu_icon_test.cpp

# Item: no deprecated GTK 4 API
check "GTK backend uses no deprecated GTK 4 API" \
	bash -c "for f in xgui/gtk/*.cpp; do $CPP -fsyntax-only -Werror=deprecated-declarations -I$ROOT/xgui -I$ROOT/xgui/gtk $GTK_FLAGS \$f || exit 1; done"

# Item: strict compiler flags (no -fpermissive, -Wextra clean)
check "Makefile.gtk uses -Wextra and not -fpermissive" \
	bash -c '! grep -q -- "-fpermissive" Makefile.gtk && grep -q -- "-Wextra" Makefile.gtk'
check "sources compile cleanly with -Wall -Wextra -Werror" \
	bash -c "for f in xgui/*.cpp xgui/gtk/*.cpp; do $CPP -fsyntax-only -Wall -Wextra -Wno-unused-parameter -Werror -I$ROOT/xgui -I$ROOT/xgui/gtk $GTK_FLAGS \$f || exit 1; done"

# Item: shared mouse button decoding
_gui_check "button events decode to name and mask" tests/unit/button_decode_test.cpp

# Item: indexed class lookups
_gui_check "class lookup by name and tag is consistent" tests/unit/class_lookup_test.cpp

# GTK 4 port: application lifecycle, menu actions, toolbar buttons, drag and drop
_gui_check "GtkApplication lifecycle and nested Run/Quit" tests/unit/app_lifecycle_test.cpp
_gui_check "menu items are driven by actions" tests/unit/menu_actions_test.cpp
_gui_check "toolbar buttons" tests/unit/toolbar_test.cpp
_gui_check "DndList drag and drop" tests/unit/dnd_test.cpp

# GTK 4 review: model changes, tree state, UTF-8 text, dates, modal windows, box packing
_gui_check "views follow model changes without stale rows" tests/unit/view_model_test.cpp
_gui_check "tree state of hidden rows, sort and leaves" tests/unit/tree_state_test.cpp
_gui_check "text events use UTF-8 positions" tests/unit/text_utf8_test.cpp
_gui_check "calendar date property" tests/unit/calendar_test.cpp
_gui_check "modal window destroyed while running" tests/unit/modal_destroy_test.cpp
_gui_check "box children expand only on request" tests/unit/box_expand_test.cpp
_gui_check "Quit from onclose ends the application" tests/unit/close_quit_test.cpp

# Light and dark mode (needs dbus-daemon for its fake desktop portal)
_gui_check "light, dark and desktop color scheme" tests/unit/color_scheme_test.cpp

# Smoke test: all JSON examples load
_gui_check "JSON examples load" tests/unit/examples_test.cpp

# Core unit tests
check "semantic_cast conversions" \
	bash -c "$CPP -w -I$ROOT/xgui $ROOT/tests/unit/semantic_cast_test.cpp -o $OUT/semantic_cast_test && $OUT/semantic_cast_test"
_gui_check "Model and TreeNode structure handling" tests/unit/model_tree_test.cpp

exit $FAILED
