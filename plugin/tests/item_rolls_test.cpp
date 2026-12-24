// Which affix rows a Classic item (format 0 or 2) and an expansion item may roll.
#include "item_rolls.cpp"

int main() {
    using item_rolls::RowFits;
    static_assert(RowFits(2, 0) && !RowFits(2, 1) && !RowFits(2, 100) && RowFits(0, 0) && !RowFits(0, 1));
    static_assert(RowFits(101, 0) && RowFits(101, 1) && RowFits(101, 100));
    return 0;
}
