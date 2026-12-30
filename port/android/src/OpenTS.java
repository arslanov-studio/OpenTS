// SPDX-License-Identifier: GPL-3.0-or-later
package studio.arslanov.opents;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.*;
import android.hardware.input.InputManager;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.io.File;
import static android.view.MotionEvent.*;

public final class OpenTS extends Activity implements InputManager.InputDeviceListener {
    private static final String[] NAMES = {"A","B","X","Y","L1","R1","L2","R2","L3","R3","Start","Select"};
    private static final int[] BUTTONS = {KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X,
        KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_BUTTON_R2,
        KeyEvent.KEYCODE_BUTTON_THUMBL, KeyEvent.KEYCODE_BUTTON_THUMBR, KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_BUTTON_SELECT,
        KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT, KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN, KeyEvent.KEYCODE_BACK};
    private SharedPreferences prefs;
    private File data;
    private Screen screen;
    private boolean foreground;

    public void onCreate(Bundle state) {
        super.onCreate(state);
        prefs = getSharedPreferences("controls", MODE_PRIVATE);
        menu("");
    }

    private void fullscreen() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
    }

    public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) fullscreen();
        else if (screen != null) screen.reset();
    }

    private TextView label(LinearLayout list, String title, int size) {
        TextView text = new TextView(this);
        text.setText(title);
        text.setTextSize(size);
        text.setPadding(12, 8, 12, 8);
        text.setTextColor(0xffe6f3ef);
        list.addView(text);
        return text;
    }

    private Button button(LinearLayout list, String title, View.OnClickListener action) {
        Button b = new Button(this);
        b.setText(title);
        b.setOnClickListener(action);
        list.addView(b);
        return b;
    }

    private Spinner choice(LinearLayout list, String name, String[] choices, int index) {
        LinearLayout row = new LinearLayout(this);
        list.addView(row);
        label(row, name, 17).setLayoutParams(new LinearLayout.LayoutParams(0, -2, 1));
        Spinner spinner = new Spinner(this);
        ArrayAdapter<String> adapter = new ArrayAdapter<String>(this, android.R.layout.simple_spinner_item, choices);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        spinner.setAdapter(adapter);
        spinner.setSelection(index);
        row.addView(spinner, new LinearLayout.LayoutParams(0, -2, 2));
        return spinner;
    }

    private void menu(String message) {
        ScrollView scroll = new ScrollView(this);
        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        list.setPadding(20, 12, 20, 16);
        list.setBackgroundColor(0xff102229);
        scroll.addView(list);
        label(list, "OpenTS   /   Android 4.4   ·   ARMv7", 23).setTextColor(0xff74e3be);
        File root = getExternalFilesDir(null);
        data = root == null ? null : new File(root, "gamedata");
        if (data != null) data.mkdirs();
        if (!message.isEmpty()) label(list, message, 16).setTextColor(0xffffcc83);
        button(list, "Запустить игру", new View.OnClickListener() {
            public void onClick(View v) { launch(); }
        }).requestFocus();
        button(list, "Настройки управления и языка", new View.OnClickListener() {
            public void onClick(View v) { settings(); }
        });
        label(list, "Скопируйте содержимое папки игры сюда", 16);
        label(list, data == null ? "Хранилище недоступно" : data.toString(), 15).setTextIsSelectable(true);
        label(list, "Касание — левая кнопка. Ведите пальцем для выделения. Для правого клика нажмите ПКМ и коснитесь цели. Кнопка «Назад» — Esc.", 15);
        label(list, "Экспериментальная версия без звука. Перед выходом сохраните игру.", 15);
        setContentView(scroll);
    }

    private void settings() {
        ScrollView scroll = new ScrollView(this);
        LinearLayout list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        list.setBackgroundColor(0xff102229);
        scroll.addView(list);
        label(list, "Управление и язык", 21);
        final Spinner language = choice(list, "Текст игры", new String[]{"Кириллица 1251", "Western 1252"}, prefs.getInt("lang", 0));
        final Spinner speed = choice(list, "Скорость", new String[]{"Медленно", "Обычно", "Быстро"}, prefs.getInt("speed", 1));
        final Spinner dead = choice(list, "Мёртвая зона", new String[]{"10%", "18%", "25%", "35%"}, prefs.getInt("dead", 1));
        label(list, "Левый стик двигает курсор. Правый стик и крестовина прокручивают карту.", 16);
        final Spinner[] binds = new Spinner[NAMES.length];
        for (int i = 0; i < binds.length; ++i)
            binds[i] = choice(list, NAMES[i], Controls.ACTIONS, prefs.getInt(NAMES[i], Controls.DEFAULTS[i]));
        button(list, "Сохранить", new View.OnClickListener() {
            public void onClick(View v) {
                SharedPreferences.Editor edit = prefs.edit();
                edit.putInt("lang", language.getSelectedItemPosition());
                edit.putInt("speed", speed.getSelectedItemPosition());
                edit.putInt("dead", dead.getSelectedItemPosition());
                for (int i = 0; i < binds.length; ++i) edit.putInt(NAMES[i], binds[i].getSelectedItemPosition());
                edit.apply();
                menu("");
            }
        });
        button(list, "Вернуть стандартные настройки", new View.OnClickListener() {
            public void onClick(View v) { prefs.edit().clear().apply(); settings(); }
        });
        button(list, "Отмена", new View.OnClickListener() {
            public void onClick(View v) { menu(""); }
        });
        setContentView(scroll);
    }

    private void launch() {
        String[] files = data == null ? null : data.list();
        boolean found = false;
        if (files != null) for (String file : files)
            if (file.equalsIgnoreCase("TIBSUN.MIX") && new File(data, file).isFile()) found = true;
        if (!found) {
            menu("Не найден TIBSUN.MIX. Проверьте путь ниже.");
            return;
        }
        screen = new Screen();
        setContentView(screen);
        fullscreen();
        screen.engine.start();
        screen.resumeGame();
    }

    public void onInputDeviceRemoved(int deviceId) {
        if (screen != null) screen.reset();
    }

    public void onInputDeviceAdded(int deviceId) { }
    public void onInputDeviceChanged(int deviceId) { }

    protected void onPause() {
        ((InputManager)getSystemService(INPUT_SERVICE)).unregisterInputDeviceListener(this);
        foreground = false;
        if (screen != null) {
            screen.reset();
            screen.pad.packet(254, false);
        }
        super.onPause();
    }

    protected void onResume() {
        super.onResume();
        ((InputManager)getSystemService(INPUT_SERVICE)).registerInputDeviceListener(this, null);
        foreground = true;
        if (screen != null) screen.resumeGame();
    }

    protected void onDestroy() {
        if (screen != null) {
            screen.engine.closeGame();
            screen = null;
        }
        super.onDestroy();
    }

    public boolean dispatchKeyEvent(KeyEvent event) {
        if (screen != null) {
            if (event.getKeyCode() == KeyEvent.KEYCODE_MENU) {
                if (event.getAction() == KeyEvent.ACTION_UP) screen.confirmExit();
                return true;
            }
            for (int i = 0; i < BUTTONS.length; ++i) {
                if (event.getKeyCode() != BUTTONS[i]) continue;
                int action = i < 12 ? screen.pad.mapping[i] : i == 16 ? 4 : i - 1;
                screen.pad.button(i == 16 ? 21 : i, action, event.getAction() == KeyEvent.ACTION_DOWN);
                return true;
            }
        }
        return super.dispatchKeyEvent(event);
    }

    public boolean onGenericMotionEvent(MotionEvent event) {
        if (screen == null || (event.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK)
            return super.onGenericMotionEvent(event);
        Controls pad = screen.pad;
        pad.sticks(event.getAxisValue(AXIS_X), event.getAxisValue(AXIS_Y),
            event.getAxisValue(AXIS_Z), event.getAxisValue(AXIS_RZ),
            event.getAxisValue(AXIS_HAT_X), event.getAxisValue(AXIS_HAT_Y));
        pad.button(22, pad.mapping[6], event.getAxisValue(AXIS_LTRIGGER) > .5f || event.getAxisValue(AXIS_BRAKE) > .5f);
        pad.button(23, pad.mapping[7], event.getAxisValue(AXIS_RTRIGGER) > .5f || event.getAxisValue(AXIS_GAS) > .5f);
        return true;
    }

    private final class Screen extends View implements Runnable, Engine.Listener {
        final Engine engine = new Engine(OpenTS.this, data, prefs.getInt("lang", 0) == 0, this);
        final Controls pad = new Controls(engine);
        final RectF game = new RectF();
        final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        final String[] tools = {"ПКМ", "Enter", "Esc", "Выход"};
        boolean right;
        volatile boolean ready;
        int finger = -1;
        float strip;
        long last;

        Screen() {
            super(OpenTS.this);
            setKeepScreenOn(true);
            setLayerType(View.LAYER_TYPE_SOFTWARE, null);
            pad.speed = new int[]{180,320,520}[prefs.getInt("speed", 1)];
            pad.dead = new float[]{.10f,.18f,.25f,.35f}[prefs.getInt("dead", 1)];
            for (int i = 0; i < NAMES.length; ++i) pad.mapping[i] = prefs.getInt(NAMES[i], Controls.DEFAULTS[i]);
        }

        public void frame() {
            ready = true;
            postInvalidateOnAnimation();
        }

        public void stopped(final String status) {
            runOnUiThread(new Runnable() {
                public void run() {
                    if (screen == Screen.this) {
                        removeCallbacks(Screen.this);
                        screen = null;
                        menu(status);
                    }
                }
            });
        }

        void resumeGame() {
            pad.packet(254, true);
            last = SystemClock.uptimeMillis();
            removeCallbacks(this);
            postOnAnimation(this);
        }

        void reset() {
            finger = -1;
            right = false;
            pad.reset();
            invalidate();
        }

        public void run() {
            if (!foreground || screen != this) return;
            long time = SystemClock.uptimeMillis();
            if (finger == -1 && (pad.dx != 0 || pad.dy != 0)) {
                pad.tick(Math.min(50, time - last) * .001f);
                invalidate();
            }
            last = time;
            postOnAnimation(this);
        }

        protected void onSizeChanged(int w, int h, int oldw, int oldh) {
            strip = Math.min(w * .16f, 68 * getResources().getDisplayMetrics().density);
            float scale = Math.min((w - strip) / 640f, h / 480f);
            float cx = (w - strip) / 2, cy = h / 2f;
            game.set(cx - 320 * scale, cy - 240 * scale, cx + 320 * scale, cy + 240 * scale);
        }

        protected void onDraw(Canvas canvas) {
            canvas.drawColor(0xff081316);
            paint.setTextAlign(Paint.Align.CENTER);
            paint.setTextSize(strip * .23f);
            if (ready) {
                synchronized (engine.bitmap) { canvas.drawBitmap(engine.bitmap, null, game, paint); }
            } else {
                paint.setColor(Color.WHITE);
                canvas.drawText("Запуск OpenTS…", game.centerX(), game.centerY(), paint);
            }
            float x = game.left + pad.x * game.width()/640, y = game.top + pad.y * game.height()/480;
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(4);
            paint.setColor(Color.BLACK);
            canvas.drawCircle(x, y, 7, paint);
            paint.setStrokeWidth(2);
            paint.setColor(right ? 0xffffb454 : 0xff7cffe1);
            canvas.drawCircle(x, y, 7, paint);
            paint.setStyle(Paint.Style.FILL);
            float row = getHeight() / 4f, left = getWidth() - strip;
            for (int i = 0; i < tools.length; ++i) {
                paint.setColor(i == 0 && right ? 0xff9f4d18 : 0xff16343b);
                canvas.drawRect(left, row*i, getWidth(), row*(i+1)-1, paint);
                paint.setColor(Color.WHITE);
                canvas.drawText(tools[i], left + strip/2, row*(i+.5f) + paint.getTextSize()*.35f, paint);
            }
        }

        public boolean onTouchEvent(MotionEvent event) {
            int type = event.getActionMasked();
            if (type == ACTION_CANCEL) { reset(); return true; }
            if (type == ACTION_DOWN) {
                if (event.getX() >= getWidth() - strip) {
                    int tool = (int)(4 * event.getY()/getHeight());
                    if (tool == 0) right = !right;
                    else if (tool == 3) confirmExit();
                    else if (tool == 1 || tool == 2) {
                        pad.button(24, tool + 2, true);
                        pad.button(24, 0, false);
                    }
                    invalidate();
                    return true;
                }
                if (!game.contains(event.getX(), event.getY())) return true;
                finger = event.getPointerId(0);
            }
            if (finger < 0) return true;
            int i = event.findPointerIndex(finger);
            if (i < 0) return true;
            pad.move((event.getX(i)-game.left)*640/game.width(), (event.getY(i)-game.top)*480/game.height());
            if (type == ACTION_DOWN) pad.button(20, right ? 2 : 1, true);
            if (type == ACTION_UP || (type == ACTION_POINTER_UP && event.getActionIndex() == i)) {
                pad.button(20, 0, false);
                finger = -1;
                right = false;
            }
            invalidate();
            return true;
        }

        void confirmExit() {
            new android.app.AlertDialog.Builder(OpenTS.this)
                .setMessage("Выйти из игры? Несохранённый прогресс пропадёт.")
                .setNegativeButton("Продолжить", null)
                .setPositiveButton("Выйти", new android.content.DialogInterface.OnClickListener() {
                    public void onClick(android.content.DialogInterface dialog, int which) { engine.closeGame(); }
                }).show();
        }
    }
}
