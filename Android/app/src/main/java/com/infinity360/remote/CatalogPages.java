package com.infinity360.remote;

import java.util.ArrayDeque;

/** Store cursors, not result sets. Sparse searches can advance by more than 16 rows. */
final class CatalogPages {
    private final ArrayDeque<Integer> previous = new ArrayDeque<>();
    private int current, next = -1;

    int previous() { return previous.isEmpty() ? -1 : previous.peek(); }
    int next() { return next; }
    int number() { return previous.size() + 1; }

    void clear() {
        previous.clear();
        current = 0;
        next = -1;
    }

    // Called only after the response has been checked and is still in this session.
    void received(int offset, int following) {
        if (offset == 0) clear();
        else if (offset == next) previous.push(current);
        else if (offset == previous()) previous.pop();
        else throw new IllegalArgumentException("Unknown cursor");
        current = offset;
        next = following;
    }
}
