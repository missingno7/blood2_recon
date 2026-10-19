// Generic compiler probe for a stored comparison result; independently written.
struct Cell {
    int flag;
    int value;
};

void update_flag(Cell* cell, int limit)
{
    cell->flag = (cell->value == limit);
}
