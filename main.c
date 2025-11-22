#include "array.h"
#include <math.h>
#include <raylib.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  float amp, freq;
} wave;

typedef struct {
  float x, y;
} point;

float W, H;

char str_tmp[1024];
int MAX_POINTS = 1000;

void DrawPanel(point pos, const char *title, const char *content) {
  float fs = 10;
  float gap = 5;

  float title_w = MeasureText(title, fs);
  float content_w = MeasureText(content, fs);

  int lines = 1;
  for (int i = 0; content[i] != '\0'; i++) {
    if (content[i] == '\n')
      lines++;
  }

  float box_w = fmax(title_w, content_w) + 2 * gap;

  pos.x = fmin(pos.x, W - 20 - box_w);
  pos.x = fmax(pos.x, 20);

  DrawRectangle(                 //
      pos.x,                     //
      pos.y,                     //
      box_w,                     //
      fs + lines * fs + 3 * gap, //
      DARKGRAY                   //
  );

  DrawText(title, pos.x + box_w / 2 - title_w / 2, pos.y + gap, fs, GREEN);
  DrawText(content, pos.x + gap, pos.y + fs + 2 * gap, fs, WHITE);
}

void DrawHUD(int simulation_fps, wave *signal, int max_amp) {
  DrawText("SigWave", W / 2 - 25, 20, 10, BLUE);

  sprintf(str_tmp, "FPS: %d\nSimulation FPS: %d", GetFPS(), simulation_fps);
  DrawPanel((point){20, 20}, "Info", str_tmp);

  char sig_str[4096];
  int j = 0;
  for (int i = 0; i < arr_len(signal); i++) {
    int size = sprintf(str_tmp, "amp: %.2f, freq: %.2f\n", signal[i].amp,
                       signal[i].freq);
    strcpy(sig_str + j, str_tmp);
    j += size;
  }

  sprintf(str_tmp, "Length: %ld\nMax Amplitude: %d\n%s", arr_len(signal),
          max_amp, sig_str);
  DrawPanel((point){W, 20}, "Signal", str_tmp);
}

void DrawGraph(float height, point scale, point **points) {
  float y_offset = H - (height / 2) - 10;

  DrawLine(0, y_offset - height / 2, W, y_offset - height / 2, GRAY);
  DrawLine(0, y_offset, W, y_offset, DARKGRAY);
  DrawLine(0, y_offset + height / 2, W, y_offset + height / 2, GRAY);

  float lastX = arr_len(*points) * scale.x;
  float lastY = y_offset;
  float lastZ = y_offset;
  for (int i = 0; i < arr_len(*points); i++) {
    int x = scale.x * (arr_len(*points) - 1 - i);
    int y = y_offset + scale.y * (*points)[i].y;
    int z = y_offset + scale.y * -(*points)[i].x;

    DrawLine(lastX, lastY, x, y, YELLOW);
    DrawLine(lastX, lastZ, x, z, RED);

    lastX = x;
    lastY = y;
    lastZ = z;
  }

  DrawText("y", 0, lastY - 5, 10, YELLOW);
  DrawText("x", 0, lastZ - 5, 10, RED);
}

void DrawShape(point pos, float scale, point **points, float max_amp) {
  DrawCircleLines(     //
      pos.x,           //
      pos.y,           //
      max_amp * scale, //
      DARKGRAY         //
  );

  for (int i = 1; i < arr_len(*points); i++) {
    DrawLine(                                                          //
        pos.x + scale * (*points)[i].x,                                //
        pos.y + scale * (*points)[i].y,                                //
        pos.x + scale * (*points)[i - 1].x,                            //
        pos.y + scale * (*points)[i - 1].y,                            //
        ColorLerp(BLACK, GREEN, pow(((float)i) / arr_len(*points), 2)) //
    );
  }
}

void CycleSignal(point **points, wave *signal, float time) {
  point p = {0};
  for (int i = 0; i < arr_len(signal); i++) {
    float theta = time * 2 * PI * signal[i].freq;

    point v = (point){
        cos(theta) * signal[i].amp, //
        sin(theta) * signal[i].amp  //
    };

    p.x += v.x;
    p.y += v.y;
  }

  arr_push(points, p);

  if (arr_len(*points) > MAX_POINTS) {
    arr_drop(points, 0);
  }
}

void DrawSignal(point pos, float scale, wave *signal, float time) {
  point p = {0};
  for (int i = 0; i < arr_len(signal); i++) {
    DrawCircleLines(                 //
        pos.x + scale * p.x,         //
        pos.y + scale * p.y,         //
        scale * signal[i].amp,       //
        i % 2 == 0 ? GRAY : DARKGRAY //
    );

    float theta = time * 2 * PI * signal[i].freq;
    point v = (point){
        cos(theta) * signal[i].amp, //
        sin(theta) * signal[i].amp  //
    };

    DrawLine(                         //
        pos.x + scale * p.x,          //
        pos.y + scale * p.y,          //
        pos.x + scale * (p.x + v.x),  //
        pos.y + scale * (p.y + v.y),  //
        i % 2 == 0 ? MAGENTA : YELLOW //
    );

    p.x += v.x;
    p.y += v.y;
  }
}

int main() {
  wave *signal = arr_new(wave);

  arr_push(&signal, (wave){8, 0.1});
  arr_push(&signal, (wave){4, 1});
  arr_push(&signal, (wave){2, 4});

  float max_amp = 0;
  for (int i = 0; i < arr_len(signal); i++)
    max_amp += fabs(signal[i].amp);

  InitWindow(0, 0, "SigWave");

  W = GetScreenWidth();
  H = GetScreenHeight();
  int simulation_fps = 60;

  point *points = arr_newc(point, MAX_POINTS);

  float time = 0;
  while (!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);

    DrawHUD(simulation_fps, signal, max_amp);

    float g_height = H / 8;
    point g_scale = {W / (MAX_POINTS - 1), g_height / (max_amp * 2)};
    DrawGraph(g_height, g_scale, &points);

    point pos = {W / 2, H / 2};
    float scale = H / (max_amp * 4);

    DrawShape(pos, scale, &points, max_amp);
    DrawSignal(pos, scale, signal, time);

    CycleSignal(&points, signal, time);

    EndDrawing();

    time += 1. / ((float)simulation_fps); // GetFrameTime();
  }

  CloseWindow();

  return 0;
}
