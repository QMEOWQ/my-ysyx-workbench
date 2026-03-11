#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

// -------------------------------------------------------------------------
// 内部辅助函数
// -------------------------------------------------------------------------

// 计算字符串长度 (避免依赖 string.h)
static size_t local_strlen(const char *s) {
    size_t len = 0;
    while (s[len] != '\0') len++;
    return len;
}

// 核心格式化函数
// out: 输出缓冲区 (如果为 NULL，则只计算长度)
// n:   缓冲区大小
// fmt: 格式化字符串
// ap:  参数列表
// 返回值: 理论上需要的字符数 (不含 \0)
static int do_vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
    size_t cnt = 0; // 已写入(或理论上应写入)的字符数

    // 辅助宏：向缓冲区写入一个字符
    #define APPEND(c) do { \
        if (out && cnt < n) out[cnt] = (c); \
        cnt++; \
    } while (0)

    // 辅助宏：向缓冲区写入字符串
    #define APPEND_STR(s) do { \
        for (const char *p = (s); *p; p++) APPEND(*p); \
    } while (0)

    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            APPEND(*fmt);
            continue;
        }

        // 处理格式说明符
        fmt++; // 跳过 '%'
        
        // 处理 %%
        if (*fmt == '%') {
            APPEND('%');
            continue;
        }

        /* ---------- 新增：解析 0 填充和宽度 ---------- */
        int pad_zero = 0;
        int width = 0;

        if (*fmt == '0') {
            pad_zero = 1;
            fmt++;
        }

        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }
        /* -------------------------------------------- */

        // 这里是一个简化版的实现，暂不处理复杂的宽度、精度(%02d等)
        // 如果需要更高级的功能，需要在此处解析 width 和 precision

        switch (*fmt) {
            case 's': {
                char *s = va_arg(ap, char *);
                if (!s) s = "(null)";
                APPEND_STR(s);
                break;
            }
            case 'd': {
                int val = va_arg(ap, int);
                char buf[32];
                int i = 0;
                
                // 处理负数
                if (val < 0) {
                    APPEND('-');
                    // 特殊处理 INT_MIN，因为 -INT_MIN 会溢出
                    // 这里简单处理，实际上可以用 unsigned 转换
                    if (val == -(1<<31)) { 
                        // 直接硬编码 INT_MIN (假设32位)
                        APPEND_STR("2147483648"); 
                        break; 
                    }
                    val = -val;
                }
                
                // 数字转字符串 (逆序)
                if (val == 0) buf[i++] = '0';
                else {
                    while (val > 0) {
                        buf[i++] = (val % 10) + '0';
                        val /= 10;
                    }
                }
                // 逆序输出
                while (i > 0) APPEND(buf[--i]);
                break;
            }
            case 'u': {
                unsigned int val = va_arg(ap, unsigned int);
                char buf[32];
                int i = 0;
                if (val == 0) buf[i++] = '0';
                else {
                    while (val > 0) {
                        buf[i++] = (val % 10) + '0';
                        val /= 10;
                    }
                }
                while (i > 0) APPEND(buf[--i]);
                break;
            }
            case 'x': 
            case 'p': {
                // 指针和 hex 通常作为 unsigned long 处理
                unsigned long val;
                if (*fmt == 'p') val = (unsigned long)va_arg(ap, void *);
                else val = va_arg(ap, unsigned int);

                char buf[32];
                int i = 0;
                if (val == 0) buf[i++] = '0';
                else {
                    while (val > 0) {
                        int digit = val % 16;
                        buf[i++] = (digit < 10) ? (digit + '0') : (digit - 10 + 'a');
                        val /= 16;
                    }
                }
                while (i > 0) APPEND(buf[--i]);
                break;
            }
            case 'c': {
                // char 在 va_arg 中会被提升为 int
                char c = (char)va_arg(ap, int);
                APPEND(c);
                break;
            }
            default:
                // 不支持的格式符，原样输出
                APPEND('%');
                APPEND(*fmt);
                break;
        }
    }

    // 确保字符串以 \0 结尾
    if (out && n > 0) {
        if (cnt < n) {
            out[cnt] = '\0';
        } else {
            out[n - 1] = '\0';
        }
    }

    return cnt;
    #undef APPEND
    #undef APPEND_STR
}

// -------------------------------------------------------------------------
// 标准接口实现
// -------------------------------------------------------------------------

int snprintf(char *out, size_t n, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = vsnprintf(out, n, fmt, ap);
    va_end(ap);
    return ret;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
    return do_vsnprintf(out, n, fmt, ap);
}

int sprintf(char *out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    // 使用 SIZE_MAX 代表无限大，但在没有 stdint.h 的情况下，
    // 我们可以传入一个非常大的数，或者修改 do_vsnprintf 逻辑处理 n=-1
    // 这里假设缓冲区足够大，传入一个较大的常量
    int ret = vsprintf(out, fmt, ap);
    va_end(ap);
    return ret;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
    // 假设输出缓冲区无限大 (实际上受限于内存)
    // 传入 (size_t)-1 也就是 SIZE_MAX
    return do_vsnprintf(out, (size_t)-1, fmt, ap);
}

int printf(const char *fmt, ...) {
    // 在 AM 环境中，printf 需要调用 putch 输出到串口/终端。
    // 为了复用代码，我们先输出到一个临时的栈缓冲区，然后用 putch 输出。
    // 注意：栈大小可能有限，大字符串可能会溢出。
    char buf[2048]; 
    
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, 2048, fmt, ap);
    va_end(ap);

    // 将缓冲区内容输出
    // 即使被截断(超过2048)，我们也只打印缓冲区内的内容
    char *p = buf;
    while (*p) {
        putch(*p);
        p++;
    }
    
    return len;
}

#endif

