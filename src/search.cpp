// search.cpp: breadth-first search with path reconstruction.
#include "pathfinder/search.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>

namespace pathfinder {

namespace {

void check_endpoint(const Grid& grid, Point p, const char* name) {
    std::string where = "(" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")";
    if (!grid.in_bounds(p)) {
        throw std::invalid_argument(std::string(name) + " " + where + " is off the map");
    }
    if (!grid.passable(p)) {
        throw std::invalid_argument(std::string(name) + " " + where + " is a blocked cell");
    }
}

// walk back from the goal through the parents, then flip it to go start -> goal
std::vector<Point> build_path(const Grid& grid, const std::vector<int>& parent, Point start,
                              Point goal) {
    std::vector<Point> path;
    for (int i = grid.index(goal); i != grid.index(start);
         i = parent[static_cast<std::size_t>(i)]) {
        path.push_back(grid.point(i));
    }
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    return path;
}

// cost of one move between neighboring cells. every move costs 1 for now;
// CP-24 makes diagonal moves cost sqrt(2).
double step_cost(Point /*from*/, Point /*to*/) { return 1.0; }

}  // namespace

SearchResult bfs(const Grid& grid, Point start, Point goal, Moves moves) {
    check_endpoint(grid, start, "start");
    check_endpoint(grid, goal, "goal");

    const int cells = grid.width() * grid.height();
    // parent[i] is the cell we came from to reach cell i; -1 means not reached yet
    std::vector<int> parent(static_cast<std::size_t>(cells), -1);
    std::vector<char> seen(static_cast<std::size_t>(cells), 0);

    // bfs visits cells in order of distance, so the first time we reach the goal is the shortest
    // way
    std::queue<Point> frontier;
    frontier.push(start);
    seen[static_cast<std::size_t>(grid.index(start))] = 1;

    SearchResult result;
    while (!frontier.empty()) {
        Point current = frontier.front();
        frontier.pop();
        ++result.explored;

        if (current == goal) {
            result.found = true;
            break;
        }

        for (Point next : grid.neighbors(current, moves)) {
            auto i = static_cast<std::size_t>(grid.index(next));
            if (!seen[i]) {
                seen[i] = 1;
                parent[i] = grid.index(current);
                frontier.push(next);
            }
        }
    }

    if (!result.found) {
        return result;
    }

    result.path = build_path(grid, parent, start, goal);
    result.length = static_cast<int>(result.path.size()) - 1;
    result.cost = result.length;
    return result;
}

SearchResult dijkstra(const Grid& grid, Point start, Point goal, Moves moves) {
    check_endpoint(grid, start, "start");
    check_endpoint(grid, goal, "goal");

    const auto cells =
        static_cast<std::size_t>(grid.width()) * static_cast<std::size_t>(grid.height());
    const double unreached = std::numeric_limits<double>::infinity();
    // dist[i]: cheapest known cost from start to cell i. parent[i]: where that path came from.
    std::vector<double> dist(cells, unreached);
    std::vector<int> parent(cells, -1);

    // the frontier hands back the cheapest entry first: (cost so far, cell index).
    // std::priority_queue normally gives the largest; std::greater flips it to the smallest.
    using Entry = std::pair<double, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;

    const int start_i = grid.index(start);
    const int goal_i = grid.index(goal);
    dist[static_cast<std::size_t>(start_i)] = 0.0;
    frontier.push({0.0, start_i});

    SearchResult result;
    while (!frontier.empty()) {
        auto [cost, i] = frontier.top();
        frontier.pop();

        // stale entry: a cheaper way to this cell was found after this entry was pushed,
        // and that cheaper entry has already been handled. skip it.
        if (cost > dist[static_cast<std::size_t>(i)]) {
            continue;
        }
        ++result.explored;

        // the cheapest entry is final, so the first time the goal comes off the queue it's optimal
        if (i == goal_i) {
            result.found = true;
            break;
        }

        const Point current = grid.point(i);
        for (Point next : grid.neighbors(current, moves)) {
            const auto j = static_cast<std::size_t>(grid.index(next));
            const double new_cost = cost + step_cost(current, next);
            if (new_cost < dist[j]) {  // found a cheaper way to next
                dist[j] = new_cost;
                parent[j] = i;
                frontier.push({new_cost, static_cast<int>(j)});
            }
        }
    }

    if (!result.found) {
        return result;
    }
    result.path = build_path(grid, parent, start, goal);
    result.length = static_cast<int>(result.path.size()) - 1;
    result.cost = dist[static_cast<std::size_t>(goal_i)];
    return result;
}

}  // namespace pathfinder