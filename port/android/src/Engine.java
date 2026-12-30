// SPDX-License-Identifier: GPL-3.0-or-later
package studio.arslanov.opents;

import android.content.Context;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import java.io.*;
import java.nio.ByteBuffer;
import java.util.concurrent.LinkedBlockingQueue;

final class Engine extends Thread implements Controls.Sink {
    interface Listener {
        void frame();
        void stopped(String message);
    }

    final Bitmap bitmap = Bitmap.createBitmap(640, 480, Bitmap.Config.RGB_565);
    final LinkedBlockingQueue<byte[]> events = new LinkedBlockingQueue<byte[]>();
    private final Context context;
    private final File data;
    private final Listener listener;
    private final boolean cyrillic;
    private volatile Process child;
    private volatile boolean closed;

    Engine(Context context, File data, boolean cyrillic, Listener listener) {
        this.context = context.getApplicationContext();
        this.data = data;
        this.listener = listener;
        this.cyrillic = cyrillic;
    }

    public void send(byte[] event) {
        if (!closed) events.offer(event);
    }

    void closeGame() {
        closed = true;
        Process p = child;
        if (p != null) p.destroy();
    }

    private void copyAsset(String name, File target) throws IOException {
        AssetManager assets = context.getAssets();
        String[] parts = assets.list(name);
        if (parts != null && parts.length > 0) {
            if (!target.isDirectory() && !target.mkdirs()) throw new IOException(target.toString());
            for (String part : parts) copyAsset(name + "/" + part, new File(target, part));
            return;
        }
        try (InputStream in = assets.open(name); OutputStream out = new FileOutputStream(target)) {
            transfer(in, out);
        }
    }

    private static void transfer(InputStream in, OutputStream out) throws IOException {
        byte[] buffer = new byte[32768];
        int n;
        while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
    }

    public void run() {
        Thread commands = null;
        String status = "";
        try {
            File home = context.getFilesDir();
            File game = new File(home, "Game");
            copyAsset("Game", game);
            copyAsset("ui", new File(home, "ui"));
            if (!game.setExecutable(true, true)) throw new IOException("Не удалось запустить Game");
            ProcessBuilder pb = new ProcessBuilder(game.getAbsolutePath(), "-DATADIR=" + data.getAbsolutePath());
            pb.directory(home);
            pb.environment().put("HOME", home.getAbsolutePath());
            pb.environment().put("SDL_VIDEO_DRIVER", "dummy");
            pb.environment().put("OPENTS_SCREEN_SIZE", "640x480");
            pb.environment().put("OPENTS_TEXT_CODEPAGE", cyrillic ? "1251" : "1252");
            if (closed) return;
            final Process p = pb.start();
            child = p;
            if (closed) return;
            final File log = new File(data.getParentFile(), "engine.log");
            new Thread(new Runnable() {
                public void run() {
                    try (InputStream err = p.getErrorStream(); OutputStream out = new FileOutputStream(log)) {
                        transfer(err, out);
                    } catch (IOException ignored) {
                        try { p.getErrorStream().close(); } catch (IOException e) { }
                    }
                }
            }, "OpenTS-log").start();
            commands = new Thread(new Runnable() {
                public void run() {
                    try (OutputStream out = p.getOutputStream()) {
                        while (!closed) {
                            out.write(events.take());
                            out.flush();
                        }
                    } catch (InterruptedException done) {
                        Thread.currentThread().interrupt();
                    } catch (IOException done) { }
                }
            }, "OpenTS-input");
            commands.start();
            DataInputStream frames = new DataInputStream(p.getInputStream());
            byte[] pixels = new byte[640 * 480 * 2];
            java.nio.Buffer buffer = ByteBuffer.wrap(pixels);
            try {
                while (!closed) {
                    frames.readFully(pixels);
                    buffer.rewind();
                    synchronized (bitmap) { bitmap.copyPixelsFromBuffer(buffer); }
                    listener.frame();
                }
            } catch (EOFException end) {
                int code = p.waitFor();
                if (code != 0) status = "Код выхода " + code + ". Журнал " + log;
            }
        } catch (Exception e) {
            status = "Ошибка запуска — " + e;
        } finally {
            closeGame();
            if (commands != null) commands.interrupt();
            listener.stopped(status);
        }
    }
}
