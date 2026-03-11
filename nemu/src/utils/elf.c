#include <common.h>
#include <stdlib.h>
#include <elf.h>

typedef struct Symbol {
    char name[64];
    vaddr_t addr;
    uint32_t size;
    struct Symbol *next;
} Symbol;

static Symbol *symbol_list = NULL;

static void add_symbol(const char *name, vaddr_t addr, uint32_t size) {
    Symbol *sym = malloc(sizeof(Symbol));
    strncpy(sym->name, name, 63);
    sym->name[63] = '\0';
    sym->addr = addr;
    sym->size = size;
    sym->next = symbol_list;
    symbol_list = sym;
}

const char* find_func_name(vaddr_t addr) {
    Symbol *curr = symbol_list;
    while (curr) {
        if (addr >= curr->addr && addr < (curr->addr + curr->size)) {
            return curr->name;
        }
        curr = curr->next;
    }
    return "???";
}

void init_elf(const char *elf_file) {
    if (elf_file == NULL) return;

    FILE *fp = fopen(elf_file, "rb");
    Assert(fp, "Can not open '%s'", elf_file);

    Elf32_Ehdr ehdr;
    if (fread(&ehdr, sizeof(Elf32_Ehdr), 1, fp) != 1) {
        panic("Failed to read ELF header");
    }

    if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) {
        panic("Not a valid ELF file");
    }

    Elf32_Shdr shdr;
    long symtab_offset = 0;
    long strtab_offset = 0;
    long symtab_size = 0;

    for (int i = 0; i < ehdr.e_shnum; i++) {
        fseek(fp, ehdr.e_shoff + i * sizeof(Elf32_Shdr), SEEK_SET);
        if (fread(&shdr, sizeof(Elf32_Shdr), 1, fp) != 1) {
            panic("Failed to read section header");
        }

        if (shdr.sh_type == SHT_SYMTAB) {
            symtab_offset = shdr.sh_offset;
            symtab_size = shdr.sh_size;
            
            int strtab_index = shdr.sh_link;
            
            Elf32_Shdr strtab_shdr;
            fseek(fp, ehdr.e_shoff + strtab_index * sizeof(Elf32_Shdr), SEEK_SET);
            // === 修复点 1：检查 fread 返回值 ===
            if (fread(&strtab_shdr, sizeof(Elf32_Shdr), 1, fp) != 1) {
                panic("Failed to read string table header");
            }
            // =================================
            strtab_offset = strtab_shdr.sh_offset;
            break; 
        }
    }

    if (symtab_offset == 0 || strtab_offset == 0) {
        Log("No symbol table found in %s", elf_file);
        fclose(fp);
        return;
    }

    Elf32_Sym sym;
    int num_syms = symtab_size / sizeof(Elf32_Sym);
    char name_buf[64];

    for (int i = 0; i < num_syms; i++) {
        fseek(fp, symtab_offset + i * sizeof(Elf32_Sym), SEEK_SET);
        // === 修复点 2：检查 fread 返回值 ===
        if (fread(&sym, sizeof(Elf32_Sym), 1, fp) != 1) {
            panic("Failed to read symbol entry");
        }
        // =================================

        if (ELF32_ST_TYPE(sym.st_info) == STT_FUNC) {
            long name_pos = strtab_offset + sym.st_name;
            fseek(fp, name_pos, SEEK_SET);
            
            int k = 0;
            char c;
            while ((c = fgetc(fp)) != EOF && c != '\0' && k < 63) {
                name_buf[k++] = c;
            }
            name_buf[k] = '\0';

            add_symbol(name_buf, sym.st_value, sym.st_size);
        }
    }

    fclose(fp);
    Log("ELF loaded: %s", elf_file);
}

// #include <common.h>
// #include <stdlib.h>
// #include <elf.h>

// // 定义链表节点，用于存储函数符号信息
// typedef struct Symbol {
//     char name[64];      // 函数名
//     vaddr_t addr;       // 起始地址
//     uint32_t size;      // 函数大小
//     struct Symbol *next;
// } Symbol;

// static Symbol *symbol_list = NULL;

// // 插入符号到链表头
// static void add_symbol(const char *name, vaddr_t addr, uint32_t size) 
// {
//     Symbol *sym = malloc(sizeof(Symbol));
//     strncpy(sym->name, name, 63);
//     sym->name[63] = '\0';
//     sym->addr = addr;
//     sym->size = size;
//     sym->next = symbol_list;
//     symbol_list = sym;
// }

// // 根据地址查找函数名
// const char* find_func_name(vaddr_t addr) 
// {
//     Symbol *curr = symbol_list;
//     while (curr) 
//     {
//         if (addr >= curr->addr && addr < (curr->addr + curr->size)) {
//             return curr->name;
//         }
//         curr = curr->next;
//     }
//     return "???";
// }

// // 解析 ELF 文件
// void init_elf(const char *elf_file) 
// {
//     if (elf_file == NULL) return;

//     FILE *fp = fopen(elf_file, "rb");
//     Assert(fp, "Can not open '%s'", elf_file);

//     // 1. 读取 ELF 头 (ELF Header)
//     Elf32_Ehdr ehdr;
//     if (fread(&ehdr, sizeof(Elf32_Ehdr), 1, fp) != 1) 
//     {
//         panic("Failed to read ELF header");
//     }

//     // 检查魔数 (Magic Number)
//     if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) 
//     {
//         panic("Not a valid ELF file");
//     }

//     // 2. 读取节头表 (Section Headers)
//     // 遍历所有节，找到符号表 (.symtab) 和 字符串表 (.strtab)
//     Elf32_Shdr shdr;
//     long symtab_offset = 0;
//     long strtab_offset = 0;
//     long symtab_size = 0;

//     for (int i = 0; i < ehdr.e_shnum; i++) 
//     {
//         // 定位到第 i 个节头
//         fseek(fp, ehdr.e_shoff + i * sizeof(Elf32_Shdr), SEEK_SET);
//         if (fread(&shdr, sizeof(Elf32_Shdr), 1, fp) != 1) 
//         {
//             panic("Failed to read section header");
//         }

//         if (shdr.sh_type == SHT_SYMTAB) 
//         {
//             // 找到了符号表
//             symtab_offset = shdr.sh_offset;
//             symtab_size = shdr.sh_size;
            
//             // 符号表的 sh_link 字段存储了对应字符串表的 Section Header Index
//             int strtab_index = shdr.sh_link;
            
//             // 读取对应的字符串表头
//             Elf32_Shdr strtab_shdr;
//             fseek(fp, ehdr.e_shoff + strtab_index * sizeof(Elf32_Shdr), SEEK_SET);
//             fread(&strtab_shdr, sizeof(Elf32_Shdr), 1, fp);
//             strtab_offset = strtab_shdr.sh_offset;
            
//             // 找到了就退出循环 (通常只有一个符号表)
//             break; 
//         }
//     }

//     if (symtab_offset == 0 || strtab_offset == 0) 
//     {
//         Log("No symbol table found in %s", elf_file);
//         fclose(fp);
//         return;
//     }

//     // 3. 读取符号表项 (Symbol Entries)
//     Elf32_Sym sym;
//     int num_syms = symtab_size / sizeof(Elf32_Sym);
//     char name_buf[64];

//     for (int i = 0; i < num_syms; i++) 
//     {
//         // 读取第 i 个符号
//         fseek(fp, symtab_offset + i * sizeof(Elf32_Sym), SEEK_SET);
//         fread(&sym, sizeof(Elf32_Sym), 1, fp);

//         // 我们只关心函数类型的符号 (STT_FUNC)
//         if (ELF32_ST_TYPE(sym.st_info) == STT_FUNC) 
//         {
//             // 根据 st_name (偏移量) 去字符串表读取函数名
//             long name_pos = strtab_offset + sym.st_name;
//             fseek(fp, name_pos, SEEK_SET);
            
//             // 简单地读取字符串
//             int k = 0;
//             char c;
//             while ((c = fgetc(fp)) != EOF && c != '\0' && k < 63) 
//             {
//                 name_buf[k++] = c;
//             }
//             name_buf[k] = '\0';

//             // 添加到链表
//             add_symbol(name_buf, sym.st_value, sym.st_size);
//         }
//     }

//     fclose(fp);
//     Log("ELF loaded: %s", elf_file);
// }
