// Generic probe for a stored comparison against a literal.
struct CellValue {
    int flag;
    int value;
};

void update_from_member(CellValue* cell)
{
    cell->flag = (cell->value == 0);
}
