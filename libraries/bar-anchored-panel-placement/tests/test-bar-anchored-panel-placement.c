#include <glib.h>

#include "bar-anchored-panel-placement.h"

static const struct bar_anchored_panel_area top_bar_area = {1920, 1200, 24, 0};

static void
test_top_bar_opens_below_it(void)
{
    struct bar_anchored_panel_placement placement = bar_anchored_panel_place(&top_bar_area, 1000, 12, 360, 4);

    g_assert_true(placement.opens_downward);
    g_assert_cmpint(placement.vertical_margin, ==, 28);
    g_assert_cmpint(placement.horizontal_margin, ==, 820);
}

/* Near the right edge, as the network block usually is, the panel stays on screen. */
static void
test_edges_keep_the_panel_on_screen(void)
{
    struct bar_anchored_panel_placement right = bar_anchored_panel_place(&top_bar_area, 1900, 12, 360, 4);
    struct bar_anchored_panel_placement left  = bar_anchored_panel_place(&top_bar_area, 10, 12, 360, 4);

    g_assert_cmpint(right.horizontal_margin, ==, 1920 - 360 - 4);
    g_assert_cmpint(left.horizontal_margin, ==, 4);
}

static void
test_bottom_bar_opens_above_it(void)
{
    const struct bar_anchored_panel_area bottom_bar_area = {1920, 1080, 0, 30};
    struct bar_anchored_panel_placement  placement       = bar_anchored_panel_place(&bottom_bar_area, 500, 1070, 360, 0);

    g_assert_false(placement.opens_downward);
    g_assert_cmpint(placement.vertical_margin, ==, 30);
}

static void
test_narrow_monitor_starts_at_left_edge(void)
{
    const struct bar_anchored_panel_area narrow_area = {300, 600, -5, 0};
    struct bar_anchored_panel_placement  placement   = bar_anchored_panel_place(&narrow_area, 150, 10, 360, 4);

    g_assert_cmpint(placement.horizontal_margin, ==, 0);
    g_assert_cmpint(placement.vertical_margin, ==, 4);
}

static const struct {
    const char *test_path;
    GTestFunc   test_function;
} registered_tests[] = {
    {"/bar-anchored-panel-placement/top-bar",    test_top_bar_opens_below_it            },
    {"/bar-anchored-panel-placement/edges",      test_edges_keep_the_panel_on_screen    },
    {"/bar-anchored-panel-placement/bottom-bar", test_bottom_bar_opens_above_it         },
    {"/bar-anchored-panel-placement/narrow",     test_narrow_monitor_starts_at_left_edge},
};

int
main(
    int   argc,
    char *argv[]
)
{
    g_test_init(&argc, &argv, NULL);

    for (size_t i = 0; i < G_N_ELEMENTS(registered_tests); i++) {
        g_test_add_func(registered_tests[i].test_path, registered_tests[i].test_function);
    }

    return g_test_run();
}
