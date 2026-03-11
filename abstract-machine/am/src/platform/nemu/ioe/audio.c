#include <am.h>
#include <nemu.h>
// #include <string.h> // to use memcpy(only make sence native machine)

#define AUDIO_FREQ_ADDR      (AUDIO_ADDR + 0x00)
#define AUDIO_CHANNELS_ADDR  (AUDIO_ADDR + 0x04)
#define AUDIO_SAMPLES_ADDR   (AUDIO_ADDR + 0x08)
#define AUDIO_SBUF_SIZE_ADDR (AUDIO_ADDR + 0x0c)
#define AUDIO_INIT_ADDR      (AUDIO_ADDR + 0x10)
#define AUDIO_COUNT_ADDR     (AUDIO_ADDR + 0x14)

// 记录 AM 侧写入流缓冲区的位置 (Write Pointer)
static int audio_wpos = 0;

static void *audio_memcpy(void *dst, const void *src, size_t n) 
{
  char *d = (char *)dst;
  const char *s = (const char *)src;
  for (size_t i = 0; i < n; i++) 
  {
    d[i] = s[i];
  }
  return dst;
}

void __am_audio_init()
{
  audio_wpos = 0;
}

void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) 
{
  // 读取流缓冲区总大小
  cfg->present = true;
  cfg->bufsize = inl(AUDIO_SBUF_SIZE_ADDR);
}

void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) 
{
  // 1. 写入参数
  outl(AUDIO_FREQ_ADDR, ctrl->freq);
  outl(AUDIO_CHANNELS_ADDR, ctrl->channels);
  outl(AUDIO_SAMPLES_ADDR, ctrl->samples);
  
  // 2. 写入 INIT 寄存器触发 NEMU 初始化
  outl(AUDIO_INIT_ADDR, 1);
  
  // 重置写指针
  audio_wpos = 0;
}

void __am_audio_status(AM_AUDIO_STATUS_T *stat) 
{
  stat->count = inl(AUDIO_COUNT_ADDR);
}

void __am_audio_play(AM_AUDIO_PLAY_T *ctl) 
{
  // 这里的 buf 是来自用户程序的一段数据，要把它写入流缓冲区
  int len = ctl->buf.end - ctl->buf.start;
  uint8_t *data = (uint8_t *)ctl->buf.start;
  
  // 1. 获取流缓冲区总大小
  int sbuf_size = inl(AUDIO_SBUF_SIZE_ADDR);

  // 2. 等待流缓冲区有足够的空闲空间
  // 空闲空间 = 总大小 - 已使用(count)
  while (sbuf_size - inl(AUDIO_COUNT_ADDR) < len) 
  {
    // 忙等待，直到 SDL 把数据取走，腾出空间
  }

  // 3. 将数据写入流缓冲区 (处理环形回绕)
  // 获取流缓冲区物理基地址 (强转为指针)
  uint8_t *audio_sbuf = (uint8_t *)(uintptr_t)AUDIO_SBUF_ADDR;

  if (audio_wpos + len < sbuf_size) 
  {
    // 没到末尾，直接拷贝
    // memcpy(audio_sbuf + audio_wpos, data, len);
    audio_memcpy(audio_sbuf + audio_wpos, data, len);
    audio_wpos += len;
  } 
  else 
  {
    // 到了末尾，分两段拷贝
    int first_part = sbuf_size - audio_wpos;
    // memcpy(audio_sbuf + audio_wpos, data, first_part);
    // memcpy(audio_sbuf, data + first_part, len - first_part);
    audio_memcpy(audio_sbuf + audio_wpos, data, first_part);
    audio_memcpy(audio_sbuf, data + first_part, len - first_part);
    audio_wpos = len - first_part; // 更新写指针到新位置
  }

  // 4. 原子更新 count
  // 必须先把数据写进去，再增加 count，否则 SDL 可能读到脏数据
  // 由于 NEMU 是单线程执行客户代码的，这里直接读改写是安全的
  uint32_t count = inl(AUDIO_COUNT_ADDR);
  outl(AUDIO_COUNT_ADDR, count + len);
}

// void __am_audio_init() {
// }

// void __am_audio_config(AM_AUDIO_CONFIG_T *cfg) {
//   cfg->present = false;
// }

// void __am_audio_ctrl(AM_AUDIO_CTRL_T *ctrl) {
// }

// void __am_audio_status(AM_AUDIO_STATUS_T *stat) {
//   stat->count = 0;
// }

// void __am_audio_play(AM_AUDIO_PLAY_T *ctl) {
// }
