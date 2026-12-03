#include "army_orders.h"

void w2c_setMoveData(const W2cSelection *selection, W2cMove *move)
{
    move->from = selection->leader->position;
    move->to = selection->leader->destination;
    move->status = selection->status;
    move->bonus = selection->bonus;
}

void w2c_projectRoute(W2cRoutePreview *preview, W2cPoint start, const uint8_t *path)
{
    static const int8_t dx[8] = {0,1,1,1,0,-1,-1,-1};
    static const int8_t dy[8] = {-1,-1,0,1,1,1,0,-1};
    preview->count = 0;
    while (preview->count < W2C_PATH_LENGTH && path[preview->count] != W2C_END_OF_PATH) {
        uint8_t direction = path[preview->count];
        start.x += dx[direction];
        start.y += dy[direction];
        preview->points[preview->count++] = start;
    }
    preview->endpoint = start;
    preview->cursor = 0;
}

void w2c_setSelectedArmyDestination(W2cSelection *selection, int16_t large_map, int16_t refresh)
{
    if (!selection->leader)
        return;
    W2cPoint mouse, tile;
    selection->mouse_position(selection, &mouse);
    if (large_map) {
        tile.x = selection->viewport.x + (mouse.x - 16) / 40;
        tile.y = selection->viewport.y + (mouse.y - 30) / 40;
    } else {
        tile.x = (mouse.x - 400) / 2;
        tile.y = (mouse.y - 30) / 2;
    }
    if (!selection->tile_visible(selection, tile))
        return;
    w2c_orderSelectedArmyToTile(selection, tile, refresh);
}

int w2c_orderSelectedArmyToTile(W2cSelection *selection, W2cPoint tile, int16_t refresh)
{
    if (!selection->leader)
        return 0;
    int cancel = tile.x == selection->leader->position.x && tile.y == selection->leader->position.y;
    W2cPoint order = tile;
    if (cancel)
        order.x = order.y = -1;
    for (unsigned i = 0; i < 8; ++i) {
        if (selection->armies[i])
            selection->armies[i]->destination = order;
    }
    if (cancel) {
        selection->notify(selection, W2C_REDRAW_ORDERS);
        return 1;
    }
    W2cMove move;
    w2c_setMoveData(selection, &move);
    if (!w2c_testMovement(selection->movement, &move)) {
        selection->notify(selection, W2C_ORDER_REJECTED);
        return 0;
    }
    w2c_projectRoute(&selection->preview, selection->leader->position, move.path);
    int16_t budget = selection->multiple ? selection->group_movement_points : selection->leader->movement_points;
    /* The original discards the local cost buffer after reading the return count. */
    selection->preview.affordable = w2c_generateCosting(&move, selection->movement->terrain, budget, 0);
    selection->notify(selection, W2C_REDRAW_ORDERS);
    if (refresh)
        selection->notify(selection, W2C_REFRESH_DISPLAY);
    return 1;
}
