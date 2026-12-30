// SPDX-License-Identifier: GPL-3.0-or-later
package studio.arslanov.opents;
import java.util.ArrayList;

public class ControlsTest {
    public static void main(String[] args) {
        final ArrayList<byte[]> log = new ArrayList<byte[]>();
        Controls pad = new Controls(new Controls.Sink() {
            public void send(byte[] data) { log.add(data); }
        });
        pad.move(720, 600);
        byte[] p = log.remove(0);
        assert p.length == 6 && p[0] == 0 && (p[2]&255) == 127 && p[3] == 2;
        assert (p[4]&255) == 223 && p[5] == 1;
        pad.sticks(.1f, -.1f, .1f, -.1f, 0, 0);
        pad.tick(1);
        assert log.isEmpty();
        pad.sticks(-1, -1, 0, 0, 0, 0);
        pad.tick(3);
        assert pad.x == 0 && pad.y == 0;
        log.clear();
        pad.mapping[0] = 2;
        pad.button(0, pad.mapping[0], true);
        pad.button(0, 2, true);
        pad.button(20, 2, true);
        pad.button(0, 2, false);
        assert log.size() == 1 && log.get(0)[0] == 2 && log.get(0)[1] == 1;
        pad.reset();
        assert log.size() == 2 && log.get(1)[1] == 0;
        log.clear();
        pad.sticks(0, 0, 1, 0, 0, -1);
        pad.sticks(0, 0, 0, 0, 0, 0);
        assert log.size() == 4 && log.get(0)[0] == 12 && log.get(1)[0] == 13;
        assert log.get(2)[1] == 0 && log.get(3)[1] == 0;
        log.clear();
        pad.button(20, 1, true);
        pad.move(300, 240);
        pad.button(20, 1, false);
        assert log.size() == 3 && log.get(1)[0] == 0 && log.get(2)[1] == 0;
        System.out.println("Controls OK");
    }
}
