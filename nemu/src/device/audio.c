/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <common.h>
#include <device/map.h>
#include <SDL2/SDL.h>

// 根据 nemu/include/generated/autoconf.h 或手动定义
// 确保这些地址与 AM 中定义的一致
#define AUDIO_CTL_ADDR 0xa0000200
#define AUDIO_SBUF_ADDR 0xa1200000 // 手动定义
#define CONFIG_SB_SIZE 0x10000 // 64KB

enum {
  reg_freq,
  reg_channels,
  reg_samples,
  reg_sbuf_size,
  reg_init,
  reg_count,
  nr_reg
};

static uint8_t *sbuf = NULL;  // 流缓冲区物理内存
static uint32_t *audio_base = NULL; // 控制寄存器基地址

// 记录 NEMU 侧读取流缓冲区的位置 (Read Pointer)
static int audio_rpos = 0;

static void audio_callback(void *userdata, uint8_t *stream, int len)
{
  // 1. 获取当前缓冲区中有多少有效数据（count）
  int nread = len;
  if(audio_base[reg_count] < len)
  {
    nread = audio_base[reg_count];
  }

  // 2. 将数据从 sbuf 复制到 SDL 的 stream
  // 需要处理环形回绕：如果 current_pos + len > size，则分两段复制
  // 为了防止 AM 同时在写 count 导致竞争，这里简单加锁 (虽然 PA 环境单线程 CPU 也可以不加，但加上更规范)
  SDL_LockAudio();

  if(audio_rpos + nread < CONFIG_SB_SIZE)
  {
    // 还没读到末尾，直接复制
    memcpy(stream, sbuf + audio_rpos, nread);
    audio_rpos += nread;
  }
  else
  {
    // 读到末尾了，需要回绕到开头
    int first_part = CONFIG_SB_SIZE - audio_rpos;
    memcpy(stream, sbuf + audio_rpos, first_part);
    memcpy(stream + first_part, sbuf, nread - first_part);
    audio_rpos = nread - first_part; // 更新读指针到新位置
  }

  // 3. 更新剩余数据量 (count)
  audio_base[reg_count] -= nread;
  
  SDL_UnlockAudio();

  // 4. 如果缓冲区数据不够填满 len (比如刚开始或者卡顿了)，剩下的补 0 (静音)，防止爆音
  if (len > nread) 
  {
    memset(stream + nread, 0, len - nread);
  }
}

static void audio_init()
{
  SDL_AudioSpec s = {};
  s.freq = audio_base[reg_freq];
  s.channels = audio_base[reg_channels];
  s.samples = audio_base[reg_samples];
  s.format = AUDIO_S16SYS; // 规定为 16位有符号
  s.userdata = NULL;
  s.callback = audio_callback; // 注册回调

  // 初始化 SDL 音频子系统
  SDL_InitSubSystem(SDL_INIT_AUDIO);
  SDL_OpenAudio(&s, NULL);
  SDL_PauseAudio(0); // 开始播放
}

// 处理控制寄存器的写入
static void audio_io_handler(uint32_t offset, int len, bool is_write) 
{
  // 如果写入的是 INIT 寄存器 (offset 16 = reg_init * 4)
  if (is_write && offset == reg_init * 4) 
  {
    audio_init();
  }
}

void init_audio() 
{
  // 1. 申请 64KB 流缓冲区
  uint32_t space_size = sizeof(uint32_t) * nr_reg;
  audio_base = (uint32_t *)new_space(space_size);
  
  // 2. 注册控制寄存器 MMIO
  add_mmio_map("audio", AUDIO_CTL_ADDR, audio_base, space_size, audio_io_handler);

  // 3. 注册流缓冲区 MMIO (只当做普通内存映射即可，不需要回调)
  sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
  add_mmio_map("audio-sbuf", AUDIO_SBUF_ADDR, sbuf, CONFIG_SB_SIZE, NULL);

  // 初始化状态
  audio_base[reg_sbuf_size] = CONFIG_SB_SIZE;
  audio_base[reg_count] = 0;
  audio_rpos = 0;
}

// static void audio_io_handler(uint32_t offset, int len, bool is_write) {
// }

// void init_audio() {
//   uint32_t space_size = sizeof(uint32_t) * nr_reg;
//   audio_base = (uint32_t *)new_space(space_size);
// #ifdef CONFIG_HAS_PORT_IO
//   add_pio_map ("audio", CONFIG_AUDIO_CTL_PORT, audio_base, space_size, audio_io_handler);
// #else
//   add_mmio_map("audio", CONFIG_AUDIO_CTL_MMIO, audio_base, space_size, audio_io_handler);
// #endif

//   sbuf = (uint8_t *)new_space(CONFIG_SB_SIZE);
//   add_mmio_map("audio-sbuf", CONFIG_SB_ADDR, sbuf, CONFIG_SB_SIZE, NULL);
// }
