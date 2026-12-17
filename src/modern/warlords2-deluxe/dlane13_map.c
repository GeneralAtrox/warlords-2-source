#include "dlane13_map.h"

#include <string.h>

enum { HIDDEN = 0x124, LOW_Y = 0x175, LOW_X = 0x177, HIGH_Y = 0x179, HIGH_X = 0x17b, ARMY_COUNT = 0x181,
       ARMIES = 0x8880, DISPLAY = 669, ROUTE_POINTS = 40 };

typedef char display_size[sizeof(W2DMapDisplay) == DISPLAY ? 1 : -1];

typedef struct {
    W2DMapViewport view;
    W2DMapContents world;
    W2DArmyMap map;
    W2DArmy selected;
    W2DPoint center;
} Scene;

static void read_scene(Scene *s, const uint8_t *state, const uint8_t *tiles, const uint8_t *roads, const uint8_t *fog,
                       const uint8_t *flag_a, const uint8_t *flag_b, const uint8_t *selected, const uint8_t *show,
                       const uint8_t *steps, const uint8_t *route)
{
    memset(s, 0, sizeof *s);
    s->view.bounds.low.x = l13_rd16(state, LOW_X);
    s->view.bounds.low.y = l13_rd16(state, LOW_Y);
    s->view.bounds.high.x = l13_rd16(state, HIGH_X);
    s->view.bounds.high.y = l13_rd16(state, HIGH_Y);
    s->view.tiles = tiles;
    s->view.roads = roads;
    s->view.hidden_map = l13_rd16(state, HIDDEN) != 0;
    s->view.visibility_bit = (*flag_a || *flag_b) ? 0x80 : 0x20;
    s->view.hidden_count = fog[0];
    memcpy(s->view.fog, fog + 1, sizeof s->view.fog);
    s->map.armies = (W2DArmy *)(tiles + ARMIES);
    s->map.army_count = l13_rd16(state, ARMY_COUNT);
    memcpy(&s->selected, selected, sizeof s->selected);
    s->map.selected = &s->selected;
    s->map.route.length = l13_rd16(steps, 0);
    s->map.route.index = l13_rd16(steps, 2);
    s->map.route.end.x = l13_rd16(route, 0);
    s->map.route.end.y = l13_rd16(route, 2);
    for (uint32_t i = 0; i < ROUTE_POINTS; ++i) {
        s->map.route.points[i].x = l13_rd16(route, 4 + 4 * i);
        s->map.route.points[i].y = l13_rd16(route, 6 + 4 * i);
    }
    s->world.state = state;
    s->world.map = &s->map;
    s->world.affordable = l13_rd16(steps, 4);
    s->world.show_route = *show != 0;
    s->center.x = l13_rd16(state, L13_CENTRE_X);
    s->center.y = l13_rd16(state, L13_CENTRE_Y);
}

static void write_fog(const Scene *s, uint8_t *fog)
{
    fog[0] = s->view.hidden_count;
    memcpy(fog + 1, s->view.fog, sizeof s->view.fog);
}

/* 2.2.4 bb3d:2cdb */
void w2d_buildMapDisplayBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                               uint8_t *fog, const uint8_t *flag_a, const uint8_t *flag_b, const uint8_t *selected,
                               const uint8_t *show, const uint8_t *steps, const uint8_t *route)
{
    static Scene s;
    read_scene(&s, state, tiles, roads, fog, flag_a, flag_b, selected, show, steps, route);
    w2d_buildMapDisplay(&s.view, &s.world, (W2DMapDisplay *)display, s.center);
    write_fog(&s, fog);
}

/* 2.2.4 bb3d:0014 */
void w2d_redrawMapDisplayBlocks(uint8_t *display, const uint8_t *state, const uint8_t *tiles, const uint8_t *roads,
                                uint8_t *fog, const uint8_t *flag_a, const uint8_t *flag_b, const uint8_t *selected,
                                const uint8_t *show, const uint8_t *steps, const uint8_t *route, uint8_t *previous,
                                uint8_t *info)
{
    static Scene s;
    L13Painter painter;
    read_scene(&s, state, tiles, roads, fog, flag_a, flag_b, selected, show, steps, route);
    w2d_redrawMapDisplay(&s.view, &s.world, s.center, (W2DMapDisplay *)display, (W2DMapDisplay *)previous,
                         w2d_l13_painter(&painter, info));
    write_fog(&s, fog);
    memset(info, 0, 2 * L13_INFO);
}
