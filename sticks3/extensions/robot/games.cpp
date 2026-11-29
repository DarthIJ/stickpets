#include "games.h"

#include "creature.h"
#include "games/memory.h"
#include "sound.h"

extern Sound sound;

namespace {
void beepBackground(M5Canvas &c, int score) {
  drawWorkshop(c);
  c.fillRoundRect(9, 51, W - 18, 24, 7, SCREEN);
  c.fillRoundRect(39, 79, 57, 16, 4, STEEL);
  char rounds[20];
  snprintf(rounds, sizeof rounds, tr("Rounds %d"), score);
  {
    font::Box box(39, 79, 96, 95);
    robotText(c, rounds, 87, FAINT, font::small());
  }
  c.fillRect(0, 188, W, H - 188, SHADOW);
  // The shared 19 px lit pad reaches its label under the button. Label above instead.
  robotText(c, "A", 193, PAPER, font::small(), 22);
  robotText(c, "B", 193, PAPER, font::small(), W - 22);
}

void beepPlayer(M5Canvas &c, int, games::MemoryPhase phase, int lit) {
  drawRobot(c, W / 2, lit < 0 ? 177 : 174, .93f, phase == games::MemoryPhase::SHOW && lit < 0 ? BORED : HAPPY, PLAIN);
  if (lit >= 0) {
    int x = lit == 0 ? 26 : W - 26;
    spark(c, x, 112, 6, lit == 0 ? MINT : HONEY);
    spark(c, x + (lit == 0 ? -9 : 9), 123, 3, FAINT);
  }
}

void beepSymbol(M5Canvas &c, int x, int y, int step, uint16_t ink) {
  int r = y < 100 ? 3 : 8;
  if (step == 0) c.fillCircle(x, y, r, ink);
  else spark(c, x, y, r + 1, ink);
}

constexpr uint16_t SIGNAL[] = {PAPER};
const games::MemorySkin BEEP_SKIN = {
  {T("Beep Sequence"), T("Copy me!"), T("Hold B: stop")},
  T("Watch me!"), T("Your turn!"), T("Nice try!"), T(" beeps"), "", "",
  beepBackground, beepPlayer, beepSymbol, SIGNAL, 1,
  {MINT, HONEY}, {rgb(26, 89, 85), rgb(97, 68, 42)}, SCREEN, PAPER, PAPER, MINT, PEACH,
};
games::Memory memory(BEEP_SKIN);

class CodePath : public games::Game {
public:
  CodePath() : Game({T("Code Path"), T("A: roll   B: turn"), T("Hold B: stop")}) {}

  void start() override {
    score = 0;
    loadRoute();
  }

  bool update(const games::Input &in, float dt) override {
    if (clearedFor > 0) {
      clearedFor -= dt;
      if (clearedFor > 0) return true;
      if (score == ROUTE_COUNT) return false;
      loadRoute();
      return true;
    }
    bumpFor = max(0.0f, bumpFor - dt);
    if (in.b) {
      heading = (heading + 1) % 4;
      bumpFor = 0;
      sound.play(jingle::click);
    } else if (in.a) {
      const int nextX = x + DX[heading], nextY = y + DY[heading];
      if (nextX < 0 || nextX >= COLS || nextY < 0 || nextY >= ROWS || ROUTES[score].rows[nextY][nextX] == '#') {
        bumpFor = .65f;
        sound.play(jingle::bump);
      } else {
        x = nextX;
        y = nextY;
        visited[y][x] = true;
        bumpFor = 0;
        if (ROUTES[score].rows[y][x] == 'B') {
          score++;
          clearedFor = 1.0f;
          sound.play(jingle::star);
        } else sound.play(jingle::chirp);
      }
    }
    return true;
  }

  void draw(M5Canvas &c) override {
    constexpr int TILE = 24, LEFT = (W - COLS * TILE) / 2, TOP = 71;
    bool cleared = clearedFor > 0;
    const int route = cleared ? score - 1 : score;
    c.fillScreen(NIGHT);
    c.fillRect(0, 0, W, 31, STEEL);
    {
      font::Box box(0, 0, W, 31);
      robotText(c, text.title, 16, PAPER, font::title());
    }
    char label[32];
    snprintf(label, sizeof label, tr("Route %d of %d"), route + 1, ROUTE_COUNT);
    robotText(c, label, 49, FAINT);
    c.fillRoundRect(LEFT - 4, TOP - 4, COLS * TILE + 8, ROWS * TILE + 8, 7, SHADOW);
    for (int row = 0; row < ROWS; row++) for (int col = 0; col < COLS; col++) {
      int px = LEFT + col * TILE, py = TOP + row * TILE;
      char cell = ROUTES[route].rows[row][col];
      if (cell == '#') {
        c.fillRoundRect(px + 1, py + 1, TILE - 2, TILE - 2, 4, NIGHT);
        c.drawFastHLine(px + 7, py + 11, 10, STEEL);
        c.drawFastHLine(px + 9, py + 14, 6, STEEL);
      } else {
        c.fillRoundRect(px + 1, py + 1, TILE - 2, TILE - 2, 4, cell == 'B' ? rgb(94, 72, 39) : STEEL);
        if (cell == 'B') batteryIcon(c, px + 12, py + 12, HONEY);
        else c.fillCircle(px + 12, py + 12, visited[row][col] ? 2 : 1, visited[row][col] ? MINT : RIM);
      }
    }
    drawToken(c, LEFT + x * TILE + 12, TOP + y * TILE + 12, cleared);
    robotText(c, cleared ? T("Battery found!") : bumpFor > 0 ? T("Wall! Try a turn.") : T("Reach the battery"), 185,
              cleared ? MINT : bumpFor > 0 ? PEACH : FAINT);
    c.fillRoundRect(6, 201, 59, 23, 5, STEEL);
    c.fillRoundRect(70, 201, 59, 23, 5, STEEL);
    {
      font::Box box(6, 201, 65, 224);
      robotText(c, T("A  Roll"), 212, MINT, font::body(), 35);
    }
    {
      font::Box box(70, 201, 129, 224);
      robotText(c, T("B  Turn"), 212, HONEY, font::body(), 100);
    }
    robotText(c, T("Hold B: stop"), 233, FAINT, font::small());
  }

  int stars() const override { return score; }

private:
  static constexpr int COLS = 5, ROWS = 4, ROUTE_COUNT = 3;
  enum Heading { NORTH, EAST, SOUTH, WEST };
  struct Route { const char *rows[ROWS]; Heading heading; };
  static constexpr Route ROUTES[ROUTE_COUNT] = {
    {{"#####", "#S..#", "###B#", "#####"}, EAST},
    {{"#####", "#..S#", "#.###", "#B###"}, WEST},
    {{"#B.##", "#..##", "##..#", "###S#"}, NORTH},
  };
  static constexpr int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
  int x = 0, y = 0, heading = EAST;
  bool visited[ROWS][COLS] = {};
  float clearedFor = 0, bumpFor = 0;

  void loadRoute() {
    heading = ROUTES[score].heading;
    clearedFor = bumpFor = 0;
    for (int row = 0; row < ROWS; row++) for (int col = 0; col < COLS; col++) {
      visited[row][col] = ROUTES[score].rows[row][col] == 'S';
      if (visited[row][col]) x = col, y = row;
    }
  }

  void drawToken(M5Canvas &c, int px, int py, bool cleared) const {
    const int dx = DX[heading], dy = DY[heading];
    c.fillRoundRect(px - 8, py - 8, 17, 17, 5, cleared ? HONEY : MINT);
    // A nose that rotates with the chassis. The dark arrow points where A will move it.
    c.fillTriangle(px + dx * 7, py + dy * 7, px - dx * 4 - dy * 4, py - dy * 4 + dx * 4,
                   px - dx * 4 + dy * 4, py - dy * 4 - dx * 4, SCREEN);
  }
} path;
}  // namespace

games::Game &beepSequence = memory;
games::Game &codePath = path;
