#include <am.h>
#include <nemu.h>
// #include <stdio.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
  // 初始化代码通常留空即可
  
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  // 1. 从 VGACTL_ADDR 读取屏幕大小信息
  // NEMU 实现中：高16位是宽，低16位是高
  uint32_t screen_info = inl(VGACTL_ADDR);
  uint16_t w = screen_info >> 16;
  uint16_t h = screen_info & 0xffff;

  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, 
    .has_accel = false,
    .width = w, 
    .height = h,
    .vmemsz = 0
  };
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  // 1. 获取绘图参数
  int x = ctl->x;
  int y = ctl->y;
  int w = ctl->w;
  int h = ctl->h;
  uint32_t *pixels = (uint32_t *)ctl->pixels;

  // 2. 获取显存的起始地址 (将物理地址强转为指针)
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;

  // 3. 再次获取屏幕宽度，用于计算换行
  uint32_t screen_w = inl(VGACTL_ADDR) >> 16;

  // 4. 逐行将 pixels 拷贝到显存 fb 中
  for (int i = 0; i < h; i ++) {
    for (int j = 0; j < w; j ++) {
      // 显存中的位置 = (当前行 y+i) * 屏幕宽度 + (当前列 x+j)
      int fb_index = (y + i) * screen_w + (x + j);
      
      // 像素源中的位置 = i * 图片宽度 + j
      fb[fb_index] = pixels[i * w + j];
    }
  }

  // 5. 如果要求同步，写入同步寄存器
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}

// #include <am.h>
// #include <nemu.h>

// #define SYNC_ADDR (VGACTL_ADDR + 4)

// void __am_gpu_init(AM_GPU_FBDRAW_T *ctl) {
//   // test code
//   int i;
//   int w = 0;  // TODO: get the correct width
//   int h = 0;  // TODO: get the correct height
//   uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
//   for (i = 0; i < w * h; i ++) fb[i] = i;
//   outl(SYNC_ADDR, 1);
//   // *********
// }

// void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
//   *cfg = (AM_GPU_CONFIG_T) {
//     .present = true, .has_accel = false,
//     .width = 0, .height = 0,
//     .vmemsz = 0
//   };
// }

// void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
//   if (ctl->sync) {
//     outl(SYNC_ADDR, 1);
//   }
// }

// void __am_gpu_status(AM_GPU_STATUS_T *status) {
//   status->ready = true;
// }
