#include <gio/gio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    int count = argc > 1 ? atoi(argv[1]) : 1;

    for (int i = 0; i < count; ++i) {
        GList *apps = g_app_info_get_all();
        g_list_free_full(apps, g_object_unref);
    }

    return 0;
}
