# Chapter 28 Project: Conway’s Game of Life

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../28-康威生命游戏.md)
<!-- END LANGUAGE NAVIGATION -->

Build a desktop application using `std::gui` buttons, a speed slider, and a custom board widget. The application starts paused. Green squares are live cells.

## 28.1 The finished application

![Actual application paused with a glider, a blinker, and a stable block.](../images/life-paused.png)

| Action | Behavior |
| --- | --- |
| Start / Pause | Start or pause evolution |
| Left click while paused | Toggle a cell: place on an empty square, clear a live square |
| Hold right mouse button and drag | Pan the world while running or paused |
| Step | Advance one generation while paused |
| Clear | Pause and remove every cell |
| Load patterns | Pause and restore the example patterns |
| FPS slider | Choose 1–60 simulation generations per second |

The window targets 60 rendered frames per second independently of the simulation rate, keeping dragging and buttons responsive at slow simulation speeds. Actual performance depends on hardware and population.

![Interface guide: actions, simulation speed, custom board, and status.](../images/life-interface.png)

## 28.2 Build and run

Use a compiler built with the `std::gui` native archive. See [Optional host libraries](../../en/45-optional-libraries.md) if building from source. Keep the two project files, `example/desktop-gui/life.lep` and `life_model.lep`, in the same directory. The program uses `import std::gui;` without a library search flag.

```sh
lepus run example/desktop-gui/life.lep
lepus build example/desktop-gui/life.lep --out build/life
```

On Windows, `build/life.exe` includes the native GUI code it uses. Copy that file to another directory and run it. The application uses Win32 for its window and needs no accompanying GUI DLL.

## 28.3 Rules and a sparse world

A dead cell with exactly three live neighbors is born. A live cell survives with two or three live neighbors and dies otherwise: B3/S23. Every cell reads the previous generation, so updates must be simultaneous.

World coordinates use `int64`, including negative values. The world extends beyond the 48 by 28 cells visible in the initial viewport. A map keyed by the unambiguous string `x:y` stores membership, while two coordinate lists support iteration. Each update counts neighbors around live cells and builds new lists and a new map. Work depends on population and its neighborhood rather than the area visited by the camera. Coordinate range and available memory remain practical limits.

Deleting a cell must update both the membership map and coordinate lists to prevent ghost neighbor counts. The complete model follows.

```lepus
module life_model;
/**
 * @brief 稀疏棋盘，仅保存活细胞，视口外仍参与演化；坐标使用 int64。
 */
struct Board {
    int64 generation;
    List<int64> xs;
    List<int64> ys;
    Map<String, int64> live; }; impl Board {
    /**
     * @brief 生成无歧义坐标键。
     * @param x 世界列。
     * @param y 世界行。
     * @return 坐标字符串。
     */
    fn key(int64 x, int64 y) -> String { return x.toString() + ":" + y.toString(); }
    /**
     * @brief 清空所有细胞并重置代数。
     */
    fn reset() { self.xs.clear(); self.ys.clear(); self.live.clear(); self.generation = 0; }
    /**
     * @brief 查询世界坐标上的细胞。
     * @param x 世界列。
     * @param y 世界行。
     * @return 0 或 1。
     */
    fn at(int64 x, int64 y) -> int64 { return self.live.getOption(self.key(x, y)).unwrapOr(0); }
    /**
     * @brief 放置活细胞，已有细胞保持不变。
     * @param x 世界列。
     * @param y 世界行。
     */
    fn place(int64 x, int64 y) {
        if (self.at(x, y) == 0) { self.live.put(self.key(x, y), 1); self.xs.push(x); self.ys.push(y); }
    }
    /**
     * @brief 切换指定细胞；删除时同步维护坐标表，避免幽灵邻居。
     * @param x 世界列。
     * @param y 世界行。
     */
    fn toggle(int64 x, int64 y) {
        if (self.at(x, y) == 0) { self.place(x, y); return; }
        self.live.remove(self.key(x, y));
        let mut nx : List<int64>; let mut ny : List<int64>;
        for (int64 i in 0..self.xs.len()) {
            if (self.xs[i] != x || self.ys[i] != y) { nx.push(self.xs[i]); ny.push(self.ys[i]); }
        }
        self.xs = nx; self.ys = ny;
    }
    /**
     * @brief 累计活细胞邻居，以双缓冲同时应用 B3/S23 规则。
     */
    fn step() {
        let mut counts : Map<String, int64>; let mut cx : List<int64>; let mut cy : List<int64>;
        for (int64 i in 0..self.xs.len()) {
            for (int64 dy in -1..2) {
                for (int64 dx in -1..2) {
                    if (dx != 0 || dy != 0) {
                        let mut x : int64 = self.xs[i] + dx; let mut y : int64 = self.ys[i] + dy;
                        let mut k : String = self.key(x, y); let mut n : int64 = counts.getOption(k).unwrapOr(0);
                        if (n == 0) { cx.push(x); cy.push(y); }
                        counts.put(k, n + 1);
                    }
                }
            }
        }
        let mut nx : List<int64>; let mut ny : List<int64>; let mut next : Map<String, int64>;
        for (int64 i in 0..cx.len()) {
            let mut k : String = self.key(cx[i], cy[i]); let mut n : int64 = counts[k];
            if (n == 3 || (n == 2 && self.at(cx[i], cy[i]) == 1)) {
                nx.push(cx[i]); ny.push(cy[i]); next.put(k, 1);
            }
        }
        self.xs = nx; self.ys = ny; self.live = next; self.generation += 1;
    }
    /**
     * @brief 获取活细胞数量。
     * @return 当前活细胞数。
     */
    fn population() -> int64 { return self.xs.len(); }
    /**
     * @brief 装入滑翔机、闪烁器和静物。
     */
    fn seed() {
        self.reset();
        self.place(8, 5); self.place(9, 6); self.place(7, 7); self.place(8, 7); self.place(9, 7);
        self.place(22, 12); self.place(23, 12); self.place(24, 12);
        self.place(34, 7); self.place(35, 7); self.place(34, 8); self.place(35, 8);
    }
};
```

## 28.4 Custom drawing and input

Create the board with `customWidget()`. The drawing callback receives screen bounds. Add the viewport offset to world coordinates when drawing. Pointer callbacks receive widget-local coordinates: subtract the offset and divide by cell dimensions when selecting a cell.

Integer casts truncate toward zero. Correct negative fractional positions by subtracting one when the cast result is greater than the original value, producing floor behavior.

Right-button dragging accumulates pointer deltas. Pointer capture delivers releases even outside the board; losing focus also cancels dragging. Forward window events to `grid.handle(event)` in the event callback passed to `run`.

## 28.5 The complete window program

Mutable callbacks update the model and running state. Accumulate `frameTime()` and advance when a simulation interval has elapsed. Limit catch-up to four generations per frame, dropping excess accumulated time to preserve responsiveness. Pausing does not accumulate simulation debt.

```lepus
import std::gui;
import life_model;

/**
 * @brief 康威生命游戏：暂停编辑，自定义棋盘绘制，独立演化速率。
 */
fn main() {
    assert(openWindow(1000, 680, "Lepus | Conway's Game of Life", 1));
    setTargetFps(60);
    setBackground((uint32)0x101827ff);
    let mut font : bool = loadFont("C:/Windows/Fonts/segoeui.ttf", (int32)24, "");
    if (!font) { loadFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", (int32)24, ""); }
    let mut board : Board; board.seed();
    let mut running : bool = false; let mut elapsed : float64 = 0;
    let mut pan_x : float64 = 0; let mut pan_y : float64 = 0; let mut dragging : bool = false;
    let mut drag_x : float64 = 0; let mut drag_y : float64 = 0;
    let toggle = button("Start");
    let step = button("Step");
    let clear = button("Clear");
    let seed = button("Load patterns");
    let speed = slider(""); speed.setRange(1, 60); speed.setValue(8);
    let grid = customWidget();
    toggle.onClick(fn mut (Event event) -> void { running = !running; elapsed = 0; });
    step.onClick(fn mut (Event event) -> void { if (!running) { board.step(); } });
    clear.onClick(fn mut (Event event) -> void { running = false; elapsed = 0; board.reset(); });
    seed.onClick(fn mut (Event event) -> void { running = false; elapsed = 0; board.seed(); });
    grid.on("pointer.down", fn mut (Event event) -> void {
        if (event.code == 1) { dragging = true; drag_x = event.x; drag_y = event.y; }
        if (!running && event.code == 0) {
            float64 wx = (event.x - pan_x) / 18; float64 wy = (event.y - pan_y) / 16;
            int64 x = (int64)wx; int64 y = (int64)wy;
            if (wx < x) { x -= 1; } if (wy < y) { y -= 1; }
            board.toggle(x, y);
        }
    });
    grid.on("pointer.move", fn mut (Event event) -> void {
        if (dragging) { pan_x += event.x - drag_x; pan_y += event.y - drag_y; drag_x = event.x; drag_y = event.y; }
    });
    grid.on("pointer.up", fn mut (Event event) -> void { if (event.code == 1) { dragging = false; } });
    grid.on("focus.lost", fn mut (Event event) -> void { dragging = false; });
    grid.onDraw(fn (Rect bounds) -> void {
        drawRectangle(bounds, (uint32)0x1b293bff);
        int64 left = (int64)(-pan_x / 18) - 1; int64 top = (int64)(-pan_y / 16) - 1;
        for (int64 y in top..top + 31) {
            for (int64 x in left..left + 51) {
                uint32 color = (uint32)0x142033ff; if (board.at(x, y) == 1) { color = (uint32)0x55dfb2ff; }
                drawRectangle(Rect::at(bounds.x + pan_x + x * 18 + 1, bounds.y + pan_y + y * 16 + 1, 16, 14), color);
            }
        }
    });
    run(fn mut () -> void {
        int64 fps = (int64)speed.value();
        if (running) {
            elapsed += frameTime();
            int64 updates = 0;
            while (elapsed >= 1.0 / fps && updates < 4) { board.step(); elapsed -= 1.0 / fps; updates += 1; }
            if (updates == 4) { elapsed = 0; }
        }
        drawText("CONWAY / LIFE", Point::at(68, 24), 32, (uint32)0xf0f6ffff);
        drawText("A cellular world built with Lepus custom widgets", Point::at(68, 66), 18, (uint32)0x9fb3cfff);
        if (running) { toggle.setText("Pause"); } else { toggle.setText("Start"); }
        toggle.draw(Rect::at(68, 106, 104, 32));
        step.setEnabled(!running); step.draw(Rect::at(184, 106, 88, 32));
        clear.draw(Rect::at(284, 106, 88, 32));
        seed.draw(Rect::at(384, 106, 132, 32));
        speed.draw(Rect::at(620, 110, 196, 24));
        drawText(fps.toString() + " FPS", Point::at(840, 112), 18, (uint32)0x55dfb2ff);
        grid.draw(Rect::at(68, 158, 864, 448));
        String state = "PAUSED / EDIT"; if (running) { state = "RUNNING"; }
        drawText(state + "    Generation " + board.generation.toString() + "    Alive " + board.population().toString(), Point::at(68, 622), 18, (uint32)0x55dfb2ff);
        drawText("Paused: left click toggles. Right drag pans the world. Rule: B3/S23", Point::at(68, 650), 16, (uint32)0x9fb3cfff);
    }, fn mut (Event event) -> void { grid.handle(event); });
    grid.close(); toggle.close(); step.close(); clear.close(); seed.close(); speed.close();
}
```

## 28.6 Observe evolution and speed

![Actual running application: generation advances and the glider moves.](../images/life-running.png)

The blinker alternates between horizontal and vertical lines, the block stays stable, and the glider travels diagonally by one cell every four generations. Panning changes the viewport without changing world coordinates.

![Actual application with the simulation set to 30 generations per second.](../images/life-speed.png)

Left clicks edit only while paused. Use Step to inspect individual generations.

![Actual panned viewport with a cell placed at negative world coordinates.](../images/life-panned.png)

## 28.7 Verify the application

The headless model fixture checks negative coordinates, toggling, isolated-cell death, a stable block, a two-generation oscillator, and exact glider positions after four generations. The GUI test derives a hidden-window harness from the real example, injects process-local mouse events, and verifies placement, removal, panning, and negative-coordinate selection. It captures actual rendered frames without moving the system pointer.

```sh
python tests/lepus_desktop_life.py --compiler path/to/lepus.exe --library path/to/testing/lepus_desktop.dll
```

Use a GUI library built with `LEPUS_GUI_TESTING=ON` for this test. Normal applications do not require test hooks. The script checks both checked run and native execution and writes screenshots to `tmp/life-regression/`.

This headless program verifies the blinker period:

<!-- verify-book -->
```lepus
import life_model;

fn main() {
    let mut board : Board; board.reset();
    board.place(-1, 0); board.place(0, 0); board.place(1, 0);
    board.step();
    assert(board.at(0, -1) == 1 && board.at(0, 1) == 1);
    board.step();
    assert(board.at(-1, 0) == 1 && board.at(1, 0) == 1);
    println("{} / {}", board.population(), board.generation);
}
```

```text
3 / 2
```

## 28.8 Review and exercises

The model owns world coordinates and B3/S23 rules. The custom widget owns drawing and input. Basic controls manage application state.

1. Add a home-view button. Should it change cell coordinates?
2. Support continuous left-button painting without repeatedly toggling the same square.
3. Save and load the world, including cells outside the viewport.
4. Add zoom while preserving the world location beneath the pointer.

Suggested approaches: reset only the viewport offset; track visited cells during a drag or select one painting mode on press; serialize every live coordinate; compensate the viewport offset after changing scale.
