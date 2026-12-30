// SPDX-License-Identifier: GPL-3.0-or-later
package studio.arslanov.opents;

final class Controls {
    interface Sink { void send(byte[] data); }

    static final String[] ACTIONS = {"Выкл.", "Левая кнопка", "Правая кнопка", "Enter", "Esc",
        "S", "G", "Ctrl", "Shift", "X", "Tab", "←", "→", "↑", "↓", "Пробел", "Backspace"};
    static final int[] DEFAULTS = {1, 2, 5, 6, 7, 8, 9, 10, 0, 0, 3, 4};
    final int[] mapping = DEFAULTS.clone();
    final int[] held = new int[32];
    final int[] counts = new int[ACTIONS.length];
    final Sink sink;
    float x = 320, y = 240, dx, dy;
    float speed = 320, dead = 0.18f;

    Controls(Sink sink) { this.sink = sink; }

    void packet(int action, boolean down) {
        int px = (int)x, py = (int)y;
        sink.send(new byte[]{(byte)action, (byte)(down ? 1 : 0), (byte)px, (byte)(px >> 8),
            (byte)py, (byte)(py >> 8)});
    }

    void move(float nx, float ny) {
        x = Math.max(0, Math.min(639, nx));
        y = Math.max(0, Math.min(479, ny));
        packet(0, false);
    }

    void button(int source, int action, boolean down) {
        int old = held[source];
        if (!down) action = 0;
        if (old == action) return;
        if (old != 0 && --counts[old] == 0) packet(old, false);
        held[source] = action;
        if (action != 0 && ++counts[action] == 1) packet(action, true);
    }

    float axis(float value) {
        float amount = Math.max(0, Math.abs(value) - dead) / (1 - dead);
        return Math.copySign(amount * amount, value);
    }

    void sticks(float lx, float ly, float rx, float ry, float hx, float hy) {
        dx = axis(lx);
        dy = axis(ly);
        button(16, 11, rx < -dead || hx < -0.5f);
        button(17, 12, rx > dead || hx > 0.5f);
        button(18, 13, ry < -dead || hy < -0.5f);
        button(19, 14, ry > dead || hy > 0.5f);
    }

    void tick(float seconds) {
        if (dx != 0 || dy != 0) move(x + dx * speed * seconds, y + dy * speed * seconds);
    }

    void reset() {
        dx = dy = 0;
        for (int i = 0; i < held.length; ++i) button(i, 0, false);
    }
}
