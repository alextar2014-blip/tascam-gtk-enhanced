#include "Interface.h"
/*
  Copyright 2017 Detlef Urban <onkel@paraair.de>

  Permission to use, copy, modify, and/or distribute this software for any
  purpose with or without fee is hereby granted, provided that the above
  copyright notice and this permission notice appear in all copies.

  THIS SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
  WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
  MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
  ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
  WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
  ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
  OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <gtkmm.h>

#include "OMainWnd.h"

int main(int argc, char *argv[]) {
    auto prefs = g_settings_new(TASCAMGTK_SCHEMA_ID);
    const int pct = g_settings_get_int(prefs, "scale");
    gchar* language = g_settings_get_string(prefs, "language");
    if (!g_getenv("TGE_LANGUAGE")) {
        bool russian = !g_strcmp0(language,"ru") ||
            (!*language && g_str_has_prefix(g_get_language_names()[0],"ru"));
        g_setenv("TGE_LANGUAGE",russian?"ru":"en",TRUE);
    }
    g_free(language);
    g_object_unref(prefs);
    g_setenv("TGE_SCALE",std::to_string(pct).c_str(),FALSE);
    g_setenv("GDK_DPI_SCALE",std::to_string(ui::percent()/100.).c_str(),TRUE);
    auto id=std::string(TASCAMGTK_SCHEMA_ID)+(ui::demo()?".Demo":(ui::readOnly()?".Monitor":""));
    auto app = Gtk::Application::create(argc,argv,id);
    if (!app->register_application()) return 1;
    if (app->is_remote()) { app->activate(); return 0; }
    OMainWnd window;
    return app->run(window);
}
