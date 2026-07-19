#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

struct Pos {
  int r;
  int c;
};

static const int kRows = 20;
static const int kCols = 40;

void ClearScreen() {
#ifdef _WIN32
  system("cls");
#else
  std::cout << "\x1b[2J\x1b[H";
#endif
}

void SleepMs(int ms) {
#ifdef _WIN32
  Sleep(static_cast<DWORD>(ms));
#else
  usleep(ms * 1000);
#endif
}

#ifndef _WIN32
int GetchUnix() {
  termios oldt{};
  termios newt{};
  tcgetattr(STDIN_FILENO, &oldt);
  newt = oldt;
  newt.c_lflag &= static_cast<unsigned long>(~(ICANON | ECHO));
  tcsetattr(STDIN_FILENO, TCSANOW, &newt);
  int ch = getchar();
  tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
  return ch;
}
#endif

int GetchCompat() {
#ifdef _WIN32
  return _getch();
#else
  return GetchUnix();
#endif
}

void Render(const std::vector<std::string>& grid,
            const Pos& cursor,
            const Pos& start,
            const Pos& goal,
            bool showCursor,
            const std::string& status) {
  ClearScreen();
  std::cout << "Maze Builder + Solver (C++)\n";
  std::cout << "Arrows: move  Space: toggle wall  s: set start  e: set end\n";
  std::cout << "g: solve  c: clear walls  q: quit\n";
  if (!status.empty()) std::cout << status << "\n";
  std::cout << "\n";

  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      if (showCursor && r == cursor.r && c == cursor.c) {
        std::cout << '@';
        continue;
      }
      if (r == start.r && c == start.c) {
        std::cout << 'S';
        continue;
      }
      if (r == goal.r && c == goal.c) {
        std::cout << 'E';
        continue;
      }
      std::cout << grid[r][c];
    }
    std::cout << "\n";
  }
}

bool InBounds(int r, int c) {
  return r >= 0 && r < kRows && c >= 0 && c < kCols;
}

void ClearWalls(std::vector<std::string>& grid, const Pos& start, const Pos& goal) {
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      grid[r][c] = ' ';
    }
  }
  grid[start.r][start.c] = ' ';
  grid[goal.r][goal.c] = ' ';
}

bool SolveMaze(std::vector<std::string>& grid,
               const Pos& start,
               const Pos& goal) {
  std::vector<std::vector<int>> dist(kRows, std::vector<int>(kCols, -1));
  std::vector<std::vector<Pos>> prev(kRows, std::vector<Pos>(kCols, {-1, -1}));
  std::deque<Pos> q;
  q.push_back(start);
  dist[start.r][start.c] = 0;

  std::string status = "Solving...";
  Render(grid, start, start, goal, false, status);
  SleepMs(80);

  const int dr[4] = {-1, 1, 0, 0};
  const int dc[4] = {0, 0, -1, 1};

  while (!q.empty()) {
    Pos cur = q.front();
    q.pop_front();

    if (!(cur.r == start.r && cur.c == start.c) &&
        !(cur.r == goal.r && cur.c == goal.c)) {
      grid[cur.r][cur.c] = '.';
    }

    Render(grid, cur, start, goal, false, status);
    SleepMs(15);

    if (cur.r == goal.r && cur.c == goal.c) break;

    for (int i = 0; i < 4; ++i) {
      int nr = cur.r + dr[i];
      int nc = cur.c + dc[i];
      if (!InBounds(nr, nc)) continue;
      if (grid[nr][nc] == '#') continue;
      if (dist[nr][nc] != -1) continue;
      dist[nr][nc] = dist[cur.r][cur.c] + 1;
      prev[nr][nc] = cur;
      q.push_back({nr, nc});
    }
  }

  if (dist[goal.r][goal.c] == -1) {
    Render(grid, start, start, goal, false, "No path found. Press any key.");
    GetchCompat();
    return false;
  }

  Pos cur = goal;
  while (!(cur.r == start.r && cur.c == start.c)) {
    if (!(cur.r == goal.r && cur.c == goal.c)) grid[cur.r][cur.c] = '*';
    Render(grid, cur, start, goal, false, "Animating path...");
    SleepMs(30);
    cur = prev[cur.r][cur.c];
  }

  Render(grid, start, start, goal, false, "Done. Press any key.");
  GetchCompat();
  return true;
}

int main() {
  std::vector<std::string> grid(kRows, std::string(kCols, ' '));
  Pos cursor{0, 0};
  Pos start{0, 0};
  Pos goal{kRows - 1, kCols - 1};

  Render(grid, cursor, start, goal, true, "");
  while (true) {
    int ch = GetchCompat();
#ifdef _WIN32
    if (ch == 0 || ch == 224) {
      int key = GetchCompat();
      if (key == 72 && cursor.r > 0) cursor.r--;
      if (key == 80 && cursor.r < kRows - 1) cursor.r++;
      if (key == 75 && cursor.c > 0) cursor.c--;
      if (key == 77 && cursor.c < kCols - 1) cursor.c++;
    } else {
#else
    if (ch == 27) {
      int ch1 = GetchCompat();
      if (ch1 == '[') {
        int key = GetchCompat();
        if (key == 'A' && cursor.r > 0) cursor.r--;
        if (key == 'B' && cursor.r < kRows - 1) cursor.r++;
        if (key == 'D' && cursor.c > 0) cursor.c--;
        if (key == 'C' && cursor.c < kCols - 1) cursor.c++;
      }
    } else {
#endif
      char key = static_cast<char>(ch);
      if (key == 'q' || key == 'Q') break;
      if (key == ' ') {
        if (!(cursor.r == start.r && cursor.c == start.c) &&
            !(cursor.r == goal.r && cursor.c == goal.c)) {
          grid[cursor.r][cursor.c] = (grid[cursor.r][cursor.c] == '#') ? ' ' : '#';
        }
      } else if (key == 's' || key == 'S') {
        start = cursor;
      } else if (key == 'e' || key == 'E') {
        goal = cursor;
      } else if (key == 'c' || key == 'C') {
        ClearWalls(grid, start, goal);
      } else if (key == 'g' || key == 'G') {
        SolveMaze(grid, start, goal);
        // Clean up exploration marks for continued editing.
        for (int r = 0; r < kRows; ++r) {
          for (int c = 0; c < kCols; ++c) {
            if (grid[r][c] == '.' || grid[r][c] == '*') grid[r][c] = ' ';
          }
        }
      }
    }
    Render(grid, cursor, start, goal, true, "");
  }
  return 0;
}
