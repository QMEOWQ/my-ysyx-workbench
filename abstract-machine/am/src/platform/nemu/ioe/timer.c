#include <am.h>
#include <nemu.h>

static uint64_t boot_time = 0;

void __am_timer_init() {
  uint32_t high = inl(RTC_ADDR+4);
  uint32_t low = inl(RTC_ADDR);
  boot_time = (uint64_t)low + (((uint64_t)high) << 32);
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  uint32_t high = inl(RTC_ADDR+4);
  uint32_t low = inl(RTC_ADDR);
  uptime->us = (uint64_t)low + (((uint64_t)high) << 32) - boot_time;
}

int is_leap_year(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month(int year, int month) {
  static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (month == 2 && is_leap_year(year)) {
    return 29;
  }
  return days[month - 1];
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  uint32_t high         = inl(RTC_ADDR+4);
  uint32_t low          = inl(RTC_ADDR);
  uint64_t total_second = ((uint64_t)low + (((uint64_t)high) << 32)) / 1000000;
  total_second += 8 * 3600; // Asia/Shanghai UTC+8
  uint32_t days          = total_second / 86400;
  uint32_t second_in_day = total_second % 86400;

  rtc->year = 1970;

  while(true) {
    int days_in_year = is_leap_year(rtc->year) ? 366 : 365;
    if (days >= days_in_year) {
      days -= days_in_year;
      rtc->year++;
    } else {
      break;
    }
  }

  rtc->month = 1;

  while (1) {
    int dim = days_in_month(rtc->year, rtc->month);
    if (days >= dim) {
      days -= dim;
      rtc->month++;
    } else {
      break;
    }
  }

  rtc->day    = days + 1;
  rtc->hour   = second_in_day / 3600;
  second_in_day %= 3600;
  rtc->minute = second_in_day / 60;
  rtc->second = second_in_day % 60;
}

// // 查看实时时间
// uint64_t get_time() {
//   uint64_t now = get_time_internal();
//   return now;
// }

// // 读取 64 位时间（2个 32 位寄存器拼接）
// static uint64_t read_time() {
//   uint32_t lo = inl(RTC_ADDR);
//   uint32_t hi = inl(RTC_ADDR + 4);
//   return ((uint64_t)hi << 32) | lo;
// }

// void __am_timer_init() {
//   boot_time = read_time();
// }

// void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
//   uptime->us = read_time() - boot_time;
//   // uptime->us = read_time();
// }

// // 辅助函数：判断闰年
// static int is_leap_year(int year) {
//   return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
// }

// // 辅助函数：获取某月天数
// static int days_in_month(int year, int month) {
//   static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
//   if (month == 2 && is_leap_year(year)) {
//     return 29;
//   }
//   return days[month - 1];
// }

// void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
//   // 获取自系统启动（或 epoch）以来的微秒数
//   // 注意：NEMU 的 RTC 这里模拟的是从 1970 或启动开始的时间，单位 us
//   uint64_t us = read_time(); 
//   uint64_t total_second = us / 1000000;
  
//   // 加上时区偏移 (UTC+8)
//   total_second += 8 * 3600; 

//   uint32_t days = total_second / 86400;
//   uint32_t second_in_day = total_second % 86400;

//   rtc->year = 1970;

//   // 计算年份
//   while (1) {
//     int days_in_year = is_leap_year(rtc->year) ? 366 : 365;
//     if (days >= days_in_year) {
//       days -= days_in_year;
//       rtc->year++;
//     } else {
//       break;
//     }
//   }

//   rtc->month = 1;

//   // 计算月份
//   while (1) {
//     int dim = days_in_month(rtc->year, rtc->month);
//     if (days >= dim) {
//       days -= dim;
//       rtc->month++;
//     } else {
//       break;
//     }
//   }

//   rtc->day    = days + 1;
//   rtc->hour   = second_in_day / 3600;
//   second_in_day %= 3600;
//   rtc->minute = second_in_day / 60;
//   rtc->second = second_in_day % 60;
// }